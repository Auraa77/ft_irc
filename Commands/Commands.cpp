#include "Commands.hpp"
#include "Replies.hpp"
#include <iomanip>
#include <sstream>

void reply(Server &s, Client &c, Numeric code, const std::string &text) {
    std::ostringstream line;
    line << ':' << s.name << ' ' << std::setfill('0') << std::setw(3) << code
         << ' ' << (c.nick.empty() ? "*" : c.nick) << ' ' << text;
    s.sendLine(c, line.str());
}

static void welcome(Server &s, Client &c) {
    if (c.registered || !c.passOk || c.nick.empty() || c.username.empty())
        return;
    c.registered = true;
    reply(s, c, RPL_WELCOME, ":Welcome to ft_irc " + c.prefix());
    reply(s, c, RPL_YOURHOST, ":Your host is " + s.name + ", running version 1.0");
    reply(s, c, RPL_CREATED, ":This server was created for ft_irc");
    reply(s, c, RPL_MYINFO, s.name + " 1.0 - itkol");
}

static void pass(Server &s, Client &c, const Params &p) {
    if (c.registered)
        reply(s, c, ERR_ALREADYREGISTERED, ":You may not reregister");
    else if (p.empty() || p[0].empty())
        reply(s, c, ERR_NEEDMOREPARAMS, "PASS :Not enough parameters");
    else if (p[0] != s.password) {
        reply(s, c, ERR_PASSWDMISMATCH, ":Password incorrect");
        s.disconnect(c, "Password incorrect");
    } else {
        c.passOk = true;
        welcome(s, c);
    }
}

static bool validNick(const std::string &nick) {
    const std::string first = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ[]\\`_^{|}";
    return !nick.empty() && nick.size() <= 30 && first.find(nick[0]) != std::string::npos
        && nick.find_first_not_of(first + "0123456789-") == std::string::npos;
}

static void nick(Server &s, Client &c, const Params &p) {
    if (p.empty() || p[0].empty())
        return reply(s, c, ERR_NONICKNAMEGIVEN, ":No nickname given");
    if (!validNick(p[0]))
        return reply(s, c, ERR_ERRONEUSNICKNAME, p[0] + " :Erroneous nickname");
    Client *other = s.findClient(p[0]);
    if (other && other != &c)
        return reply(s, c, ERR_NICKNAMEINUSE, p[0] + " :Nickname is already in use");
    if (c.registered && c.nick != p[0]) {
        std::string line = ":" + c.prefix() + " NICK :" + p[0];
        s.sendLine(c, line);
        Server::Channels &rooms = s.channels();
        for (Server::Channels::iterator it = rooms.begin(); it != rooms.end(); ++it)
            if (isMember(it->second, c))
                broadcast(s, it->second, line, &c);
    }
    c.nick = p[0];
    welcome(s, c);
}

static void user(Server &s, Client &c, const Params &p) {
    if (c.registered || !c.username.empty())
        reply(s, c, ERR_ALREADYREGISTERED, ":You may not reregister");
    else if (p.size() < 4 || p[0].empty() || p[0].find_first_of("!@\t") != std::string::npos)
        reply(s, c, ERR_NEEDMOREPARAMS, "USER :Not enough parameters");
    else {
        c.username = p[0].substr(0, 32);
        c.realname = p[3];
        welcome(s, c);
    }
}

static void privmsg(Server &s, Client &c, const Params &p) {
    if (p.empty() || p[0].find_first_not_of(',') == std::string::npos)
        return reply(s, c, ERR_NORECIPIENT, ":No recipient given (PRIVMSG)");
    if (p.size() < 2 || p[1].empty())
        return reply(s, c, ERR_NOTEXTTOSEND, ":No text to send");
    std::istringstream targets(p[0]);
    std::string target;
    while (!c.closing && std::getline(targets, target, ',')) {
        if (target.empty())
            continue;
        std::string line = ":" + c.prefix() + " PRIVMSG " + target + " :" + p[1];
        if (target[0] == '#' || target[0] == '&') {
            Channel *room = s.findChannel(target);
            if (!room)
                reply(s, c, ERR_NOSUCHCHANNEL, target + " :No such channel");
            else if (!isMember(*room, c))
                reply(s, c, ERR_CANNOTSENDTOCHAN, target + " :Cannot send to channel");
            else
                broadcast(s, *room, line, &c);
        } else {
            Client *dest = s.findClient(target);
            if (!dest || !dest->registered)
                reply(s, c, ERR_NOSUCHNICK, target + " :No such nick");
            else
                s.sendLine(*dest, line);
        }
    }
}

static void ping(Server &s, Client &c, const Params &p) {
    if (p.empty() || p[0].empty())
        reply(s, c, ERR_NEEDMOREPARAMS, "PING :Not enough parameters");
    else
        s.sendLine(c, ":" + s.name + " PONG " + s.name + " :" + p[0]);
}

static void pong(Server &, Client &, const Params &) {}

static void quit(Server &s, Client &c, const Params &p) {
    s.disconnect(c, p.empty() ? "Client Quit" : p[0]);
}

static void cap(Server &s, Client &c, const Params &p) {
    if (p.empty())
        return;
    std::string prefix = ":" + s.name + " CAP " + (c.nick.empty() ? "*" : c.nick);
    std::string sub = uppercase(p[0]);
    if (sub == "LS" || sub == "LIST")
        s.sendLine(c, prefix + " " + sub + " :");
    else if (sub == "REQ")
        s.sendLine(c, prefix + " NAK :" + (p.size() > 1 ? p[1] : ""));
}

struct Command {
    const char *name;
    void (*handler)(Server &, Client &, const Params &);
    bool beforeRegistration;
};

void dispatch(Server &s, Client &c, const std::string &line) {
    static const Command table[] = {
        {"PASS", pass, true}, {"NICK", nick, true}, {"USER", user, true},
        {"CAP", cap, true}, {"PING", ping, true}, {"QUIT", quit, true},
        {"PONG", pong, false}, {"PRIVMSG", privmsg, false},
        {"JOIN", cmdJoin, false}, {"PART", cmdPart, false}, {"NAMES", cmdNames, false},
        {"TOPIC", cmdTopic, false}, {"KICK", cmdKick, false},
        {"INVITE", cmdInvite, false}, {"MODE", cmdMode, false}
    };
    Message msg = parseLine(line);
    if (msg.command.empty())
        return;
    for (size_t i = 0; i < sizeof(table) / sizeof(table[0]); ++i) {
        if (msg.command == table[i].name && (c.registered || table[i].beforeRegistration))
            return table[i].handler(s, c, msg.params);
    }
    if (!c.registered)
        reply(s, c, ERR_NOTREGISTERED, ":You have not registered");
    else
        reply(s, c, ERR_UNKNOWNCOMMAND, msg.command + " :Unknown command");
}
