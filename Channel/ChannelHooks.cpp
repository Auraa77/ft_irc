#include "../Commands/Commands.hpp"
#include "../Commands/Replies.hpp"
#include <sstream>

static void names(Server &s, Client &c, const Channel &room) {
    const std::string prefix = "= " + room.name + " :";
    // Reserve the server prefix, numeric and target before packing nicks.
    const size_t overhead = s.name.size() + c.nick.size() + 7 + prefix.size();
    std::string list;
    for (Channel::Members::const_iterator it = room.members.begin(); it != room.members.end(); ++it) {
        std::string nick = (it->isOp ? "@" : "") + it->client->nick;
        if (!list.empty() && overhead + list.size() + 1 + nick.size() > 510) {
            reply(s, c, RPL_NAMREPLY, prefix + list);
            list.clear();
        }
        if (!list.empty())
            list += ' ';
        list += nick;
    }
    if (!list.empty())
        reply(s, c, RPL_NAMREPLY, prefix + list);
}

void cmdNames(Server &s, Client &c, const Params &p) {
    if (p.empty() || p[0].empty()) {
        Server::Channels &rooms = s.channels();
        for (Server::Channels::iterator it = rooms.begin(); it != rooms.end() && !c.closing; ++it)
            names(s, c, it->second);
        return reply(s, c, RPL_ENDOFNAMES, "* :End of /NAMES list");
    }
    std::istringstream targets(p[0]);
    std::string name;
    while (!c.closing && std::getline(targets, name, ',')) {
        Channel *room = s.findChannel(name);
        if (room)
            names(s, c, *room);
        reply(s, c, RPL_ENDOFNAMES, name + " :End of /NAMES list");
    }
}

void cmdWho(Server &s, Client &c, const Params &p) {
    const std::string mask = p.empty() || p[0].empty() ? "*" : p[0];
    Channel *room = s.findChannel(mask);
    if (room) {
        Channel::Members &members = room->members;
        for (Channel::Members::iterator it = members.begin(); it != members.end() && !c.closing; ++it) {
            const Client &user = *it->client;
            reply(s, c, RPL_WHOREPLY, room->name + " " + user.username + " "
                + user.host + " " + s.name + " " + user.nick + (it->isOp ? " H@" : " H")
                + " :0 " + user.realname);
        }
    }
    reply(s, c, RPL_ENDOFWHO, mask + " :End of /WHO list");
}

static void showTopic(Server &s, Client &c, const Channel &room) {
    if (room.topic.empty())
        reply(s, c, RPL_NOTOPIC, room.name + " :No topic is set");
    else
        reply(s, c, RPL_TOPIC, room.name + " :" + room.topic);
}

static void joinOne(Server &s, Client &c, const std::string &name, const std::string &key) {
    if (name.size() < 2 || name.size() > 50 || (name[0] != '#' && name[0] != '&')
        || name.find_first_of(" \t\a,:") != std::string::npos)
        return reply(s, c, ERR_NOSUCHCHANNEL, (name.empty() ? "*" : name) + " :No such channel");
    Channel *room = s.findChannel(name);
    if (!room) {
        Channel fresh;
        fresh.name = name;
        fresh.members.push_back(Channel::Member(c, true));
        room = &s.channels().insert(std::make_pair(uppercase(name), fresh)).first->second;
    } else {
        if (isMember(*room, c))
            return;
        if (room->inviteOnly && !room->invited.count(&c))
            return reply(s, c, ERR_INVITEONLYCHAN, name + " :Cannot join channel (+i)");
        if (!room->key.empty() && key != room->key)
            return reply(s, c, ERR_BADCHANNELKEY, name + " :Cannot join channel (+k)");
        if (room->limit && room->members.size() >= room->limit)
            return reply(s, c, ERR_CHANNELISFULL, name + " :Cannot join channel (+l)");
        room->members.push_back(Channel::Member(c, false));
        room->invited.erase(&c);
    }
    broadcast(s, *room, ":" + c.prefix() + " JOIN :" + room->name, NULL);
    showTopic(s, c, *room);
    names(s, c, *room);
    reply(s, c, RPL_ENDOFNAMES, room->name + " :End of /NAMES list");
}

static void leave(Server &s, Channel &room, Client &target, const std::string &line) {
    broadcast(s, room, line, NULL);
    Server::Channels::iterator it = s.channels().find(uppercase(room.name));
    Client *op = room.remove(target);
    if (room.members.empty())
        s.channels().erase(it);
    else if (op)
        broadcast(s, room, ":" + s.name + " MODE " + room.name + " +o " + op->nick, NULL);
}

void cmdJoin(Server &s, Client &c, const Params &p) {
    if (p.empty() || p[0].empty())
        return reply(s, c, ERR_NEEDMOREPARAMS, "JOIN :Not enough parameters");
    if (p[0] == "0") {
        Server::Channels &rooms = s.channels();
        for (Server::Channels::iterator it = rooms.begin(); it != rooms.end();) {
            Channel &room = (it++)->second;
            if (isMember(room, c))
                leave(s, room, c, ":" + c.prefix() + " PART " + room.name);
        }
        return;
    }
    std::istringstream targets(p[0]), keys(p.size() > 1 ? p[1] : "");
    std::string name, key;
    while (!c.closing && std::getline(targets, name, ',')) {
        if (!std::getline(keys, key, ','))
            key.clear();
        joinOne(s, c, name, key);
    }
}

static Channel *requireMember(Server &s, Client &c, const std::string &name, bool op) {
    Channel *room = s.findChannel(name);
    if (!room)
        reply(s, c, ERR_NOSUCHCHANNEL, name + " :No such channel");
    else if (!isMember(*room, c))
        reply(s, c, ERR_NOTONCHANNEL, name + " :You're not on that channel");
    else if (op && !room->isOperator(c))
        reply(s, c, ERR_CHANOPRIVSNEEDED, name + " :You're not channel operator");
    else
        return room;
    return NULL;
}

void cmdPart(Server &s, Client &c, const Params &p) {
    if (p.empty() || p[0].empty())
        return reply(s, c, ERR_NEEDMOREPARAMS, "PART :Not enough parameters");
    std::istringstream targets(p[0]);
    std::string name;
    while (!c.closing && std::getline(targets, name, ',')) {
        Channel *room = requireMember(s, c, name, false);
        if (room)
            leave(s, *room, c, ":" + c.prefix() + " PART " + room->name
                + (p.size() > 1 ? " :" + p[1] : ""));
    }
}

void cmdTopic(Server &s, Client &c, const Params &p) {
    if (p.empty() || p[0].empty())
        return reply(s, c, ERR_NEEDMOREPARAMS, "TOPIC :Not enough parameters");
    Channel *room = requireMember(s, c, p[0], false);
    if (!room)
        return;
    if (p.size() == 1)
        return showTopic(s, c, *room);
    if (room->topicLocked && !room->isOperator(c))
        return reply(s, c, ERR_CHANOPRIVSNEEDED, room->name + " :You're not channel operator");
    room->topic = p[1];
    broadcast(s, *room, ":" + c.prefix() + " TOPIC " + room->name + " :" + room->topic, NULL);
}

void cmdKick(Server &s, Client &c, const Params &p) {
    if (p.size() < 2 || p[0].empty() || p[1].empty())
        return reply(s, c, ERR_NEEDMOREPARAMS, "KICK :Not enough parameters");
    std::istringstream targets(p[1]);
    std::string nick;
    while (!c.closing && std::getline(targets, nick, ',')) {
        Channel *room = requireMember(s, c, p[0], true);
        if (!room)
            return;
        Client *target = s.findClient(nick);
        if (!target || !target->registered)
            reply(s, c, ERR_NOSUCHNICK, nick + " :No such nick");
        else if (!isMember(*room, *target))
            reply(s, c, ERR_USERNOTINCHANNEL, nick + " " + room->name + " :They aren't on that channel");
        else
            leave(s, *room, *target, ":" + c.prefix() + " KICK " + room->name + " "
                + target->nick + " :" + (p.size() > 2 ? p[2] : c.nick));
    }
}

void cmdInvite(Server &s, Client &c, const Params &p) {
    if (p.size() < 2 || p[0].empty() || p[1].empty())
        return reply(s, c, ERR_NEEDMOREPARAMS, "INVITE :Not enough parameters");
    Channel *room = requireMember(s, c, p[1], true);
    if (!room)
        return;
    Client *target = s.findClient(p[0]);
    if (!target || !target->registered)
        return reply(s, c, ERR_NOSUCHNICK, p[0] + " :No such nick");
    if (isMember(*room, *target))
        return reply(s, c, ERR_USERONCHANNEL, target->nick + " " + room->name + " :is already on channel");
    room->invited.insert(target);
    reply(s, c, RPL_INVITING, target->nick + " " + room->name);
    s.sendLine(*target, ":" + c.prefix() + " INVITE " + target->nick + " :" + room->name);
}
