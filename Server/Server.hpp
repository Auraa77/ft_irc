#ifndef SERVER_HPP
#define SERVER_HPP

#include "../Client/Client.hpp"
#include "../Channel/Channel.hpp"
#include <map>
#include <poll.h>
#include <vector>

class Server {
public:
    typedef std::map<std::string, Channel> Channels;
    Server(unsigned short port, const std::string &secret);
    ~Server();
    void run();
    void sendLine(Client &client, const std::string &line);
    void disconnect(Client &client, const std::string &reason);
    Client *findClient(const std::string &nick);
    Channel *findChannel(const std::string &name);
    Channel &createChannel(const std::string &name);
    void removeChannel(const std::string &name);
    Channels &channels() { return rooms; }
    const std::string name, password;

private:
    Server(const Server &);
    Server &operator=(const Server &);
    typedef std::map<int, Client> Clients;
    Clients clients;
    Channels rooms;
    std::vector<pollfd> fds;
    int preparePoll();
    void handleClientEvents(Client &client, short events);
    void acceptClient();
    void receive(Client &client);
    void flush(Client &client);
    void cleanup();
};

#endif
