#include "../Commands/Commands.hpp"
#include <arpa/inet.h>
#include <cerrno>
#include <csignal>
#include <fcntl.h>
#include <new>
#include <stdexcept>
#include <sys/socket.h>
#include <unistd.h>

static volatile sig_atomic_t stopping = 0;

static void stop(int) { stopping = 1; }

Server::Server(unsigned short port, const std::string &secret)
    : name("irc.local"), password(secret), fds(1) {
    if (signal(SIGINT, stop) == SIG_ERR || signal(SIGTERM, stop) == SIG_ERR
        || signal(SIGPIPE, SIG_IGN) == SIG_ERR)
        throw std::runtime_error("signal setup failed");
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0)
        throw std::runtime_error("socket failed");
    sockaddr_in addr = sockaddr_in();
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);
    int yes = 1;
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) < 0
        || fcntl(fd, F_SETFL, O_NONBLOCK) < 0
        || bind(fd, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) < 0
        || listen(fd, SOMAXCONN) < 0) {
        close(fd);
        throw std::runtime_error("cannot listen on requested port");
    }
    fds[0].fd = fd;
    fds[0].events = POLLIN;
}

Server::~Server() {
    for (size_t i = 0; i < fds.size(); ++i)
        close(fds[i].fd);
}

void Server::acceptClient() {
    sockaddr_in addr;
    socklen_t len = sizeof(addr);
    int fd = accept(fds[0].fd, reinterpret_cast<sockaddr *>(&addr), &len);
    if (fd < 0)
        return;
    char host[INET_ADDRSTRLEN];
    if (fcntl(fd, F_SETFL, O_NONBLOCK) < 0
        || !inet_ntop(AF_INET, &addr.sin_addr, host, sizeof(host))) {
        close(fd);
        return;
    }
    try {
        pollfd entry = {fd, POLLIN, 0};
        clients.insert(std::make_pair(fd, Client(fd, host)));
        fds.push_back(entry);
    } catch (const std::bad_alloc &) {
        clients.erase(fd);
        close(fd);
    }
}

// Defer destruction until cleanup: a broadcast may still be iterating members.
static void drop(Client &c) {
    c.closing = true;
    c.pending = 0;
}

void Server::sendLine(Client &c, const std::string &line) {
    const size_t limit = 16 * 1024 * 1024;
    const size_t chunkSize = 32 * 1024;
    if (c.closing)
        return;
    const size_t length = line.size() > 510 ? 510 : line.size();
    try {
        if (length + 2 > limit - c.pending) {
            drop(c);
            c.quitReason = "Send queue exceeded";
            return;
        }
        if (c.output.size() + length + 2 > chunkSize) {
            c.chunks.push_back(std::string());
            c.chunks.back().swap(c.output);
        }
        c.output.append(line, 0, length);
        c.output += "\r\n";
        c.pending += length + 2;
    } catch (const std::bad_alloc &) {
        drop(c);
    }
}

void Server::flush(Client &c) {
    const std::string &front = c.chunks.empty() ? c.output : c.chunks.front();
    ssize_t n = send(c.fd, front.data() + c.outputOffset, front.size() - c.outputOffset, 0);
    if (n <= 0) {
        drop(c);
        return;
    }
    c.pending -= n;
    c.outputOffset += n;
    if (c.outputOffset == front.size()) {
        c.outputOffset = 0;
        if (c.chunks.empty())
            c.output.clear();
        else
            c.chunks.pop_front();
    }
}

void Server::receive(Client &c) {
    char buffer[4096];
    ssize_t n = recv(c.fd, buffer, sizeof(buffer), 0);
    if (n < 0) {
        drop(c);
        return;
    }
    if (n == 0) {
        disconnect(c, "Connection closed");
        return;
    }
    c.input.append(buffer, n);
    size_t end;
    while (!c.closing && (end = c.input.find('\n')) != std::string::npos) {
        std::string line = c.input.substr(0, end);
        c.input.erase(0, end + 1);
        if (!line.empty() && line[line.size() - 1] == '\r')
            line.erase(line.size() - 1);
        if (line.size() > 510 || line.find_first_of("\r\0", 0, 2) != std::string::npos) {
            disconnect(c, "Invalid line");
            return;
        }
        if (!line.empty())
            dispatch(*this, c, line);
    }
    if (!c.closing && c.input.size() > 511)
        disconnect(c, "Line too long");
}

void Server::disconnect(Client &c, const std::string &reason) {
    c.closing = true;
    c.quitReason = reason;
}

void Server::cleanup() {
    for (size_t i = fds.size() - 1; i > 0; --i) {
        Clients::iterator it = clients.find(fds[i].fd);
        Client &c = it->second;
        if (!c.closing || c.pending)
            continue;
        try {
            cleanupChannels(*this, c);
        } catch (const std::bad_alloc &) {
            forgetClient(*this, c);
        }
        close(c.fd);
        clients.erase(it);
        fds[i] = fds.back();
        fds.pop_back();
    }
}

int Server::preparePoll()
{
    int timeout = 1000;
    // Index 0 is the listening socket. Only clients have output queues.
    for (size_t i = 1; i < fds.size(); ++i)
    {
        const Client &client = clients.find(fds[i].fd)->second;
        fds[i].events = POLLIN;
        if (client.closing)
        {
            // Try to deliver the last reply without waiting for a slow client.
            fds[i].events = 0;
            timeout = 0;
        }
        if (client.pending > 0)
            fds[i].events |= POLLOUT;
    }
    return timeout;
}

void Server::handleClientEvents(Client &client, short events)
{
    if (events & (POLLERR | POLLHUP | POLLNVAL))
        return drop(client);
    if (client.closing && !(events & POLLOUT))
        return drop(client);

    try
    {
        if ((events & POLLIN) && !client.closing)
            receive(client);
        if ((events & POLLOUT) && client.pending > 0)
            flush(client);
    }
    catch (const std::bad_alloc &)
    {
        drop(client);
    }
}

void Server::run()
{
    while (!stopping)
    {
        int timeout = preparePoll();
        if (poll(&fds[0], fds.size(), timeout) < 0)
        {
            if (errno == EINTR)
                continue;
            throw std::runtime_error("poll failed");
        }
        if (fds[0].revents & (POLLERR | POLLHUP | POLLNVAL))
            throw std::runtime_error("listener failed");
        size_t polledCount = fds.size();
        if (fds[0].revents & POLLIN)
            acceptClient();

        // New clients must wait for the next poll before any I/O.
        for (size_t i = polledCount - 1; i > 0; --i)
        {
            Client &client = clients.find(fds[i].fd)->second;
            handleClientEvents(client, fds[i].revents);
        }
        cleanup();
    }
}

Client *Server::findClient(const std::string &nick) {
    const std::string key = uppercase(nick);
    for (Clients::iterator it = clients.begin(); it != clients.end(); ++it) {
        Client &c = it->second;
        if (!c.closing && !c.nick.empty() && uppercase(c.nick) == key)
            return &c;
    }
    return NULL;
}

Channel *Server::findChannel(const std::string &room) {
    Channels::iterator it = rooms.find(uppercase(room));
    return it == rooms.end() ? NULL : &it->second;
}

Channel &Server::createChannel(const std::string &room) {
    return rooms[uppercase(room)];
}

void Server::removeChannel(const std::string &room) {
    rooms.erase(uppercase(room));
}
