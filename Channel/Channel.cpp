#include "../Commands/Commands.hpp"
#include <new>

Channel::Channel() : inviteOnly(false), topicLocked(true), limit(0) {}

Channel::Member *Channel::findMember(const Client &c) {
    for (Members::iterator it = members.begin(); it != members.end(); ++it)
        if (it->client == &c)
            return &*it;
    return NULL;
}

bool Channel::isOperator(const Client &c) const {
    for (Members::const_iterator it = members.begin(); it != members.end(); ++it)
        if (it->client == &c)
            return it->isOp;
    return false;
}

bool isMember(const Channel &room, const Client &c) {
    for (Channel::Members::const_iterator it = room.members.begin(); it != room.members.end(); ++it)
        if (it->client == &c)
            return true;
    return false;
}

// Return the newly promoted client, if any. Keep this path allocation-free.
Client *Channel::remove(Client &c) {
    invited.erase(&c);
    Members::iterator it = members.begin();
    while (it != members.end() && it->client != &c)
        ++it;
    if (it == members.end())
        return NULL;
    bool wasOp = it->isOp;
    members.erase(it);
    if (!wasOp)
        return NULL;
    Member *next = NULL;
    for (it = members.begin(); it != members.end(); ++it) {
        if (it->client->closing)
            continue;
        if (it->isOp)
            return NULL;
        if (!next)
            next = &*it;
    }
    if (!next)
        return NULL;
    next->isOp = true;
    return next->client;
}

void broadcast(Server &s, Channel &room, const std::string &line, const Client *except) {
    for (Channel::Members::iterator it = room.members.begin(); it != room.members.end(); ++it)
        if (it->client != except)
            s.sendLine(*it->client, line);
}

void notifyPeers(Server &s, Client &c, const std::string &line) {
    std::set<Client *> sent;
    Server::Channels &rooms = s.channels();
    for (Server::Channels::iterator r = rooms.begin(); r != rooms.end(); ++r) {
        if (!isMember(r->second, c))
            continue;
        Channel::Members &members = r->second.members;
        for (Channel::Members::iterator it = members.begin(); it != members.end(); ++it)
            if (it->client != &c && sent.insert(it->client).second)
                s.sendLine(*it->client, line);
    }
}

static void detach(Server &s, Client &c, bool announce) {
    Server::Channels &rooms = s.channels();
    for (Server::Channels::iterator it = rooms.begin(); it != rooms.end();) {
        Channel &room = it->second;
        Client *op = room.remove(c);
        if (room.members.empty()) {
            rooms.erase(it++);
            continue;
        }
        if (announce && op)
            broadcast(s, room, ":" + s.name + " MODE " + room.name + " +o " + op->nick, NULL);
        ++it;
    }
}

void forgetClient(Server &s, Client &c) {
    detach(s, c, false);
}

void cleanupChannels(Server &s, Client &c) {
    try {
        if (c.registered)
            notifyPeers(s, c, ":" + c.prefix() + " QUIT :"
                + (c.quitReason.empty() ? "Connection closed" : c.quitReason));
        detach(s, c, true);
    } catch (const std::bad_alloc &) {
        forgetClient(s, c);
    }
}
