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
    if (c.registered || c.negotiating || !c.passOk || c.nick.empty() || c.username.empty())
        return;
    c.registered = true;
    reply(s, c, RPL_WELCOME, ":Welcome to ft_irc " + c.prefix());
    reply(s, c, RPL_YOURHOST, ":Your host is " + s.name + ", running version 1.0");
    reply(s, c, RPL_CREATED, ":This server was created for ft_irc");
    reply(s, c, RPL_MYINFO, s.name + " 1.0 - itkol");
    reply(s, c, RPL_ISUPPORT, "CHANTYPES=#& PREFIX=(o)@ CHANMODES=,k,l,it CASEMAPPING=ascii NICKLEN=30 CHANNELLEN=50 :are supported by this server");
    reply(s, c, RPL_MOTDSTART, ":- " + s.name + " Message of the day -");
    reply(s, c, RPL_MOTD, ":- Welcome! Try /msg HelpBot help");
    reply(s, c, RPL_ENDOFMOTD, ":End of /MOTD command");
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
    if ((other && other != &c) || uppercase(p[0]) == "HELPBOT")
        return reply(s, c, ERR_NICKNAMEINUSE, p[0] + " :Nickname is already in use");
    if (c.registered && c.nick != p[0]) {
        std::string line = ":" + c.prefix() + " NICK :" + p[0];
        s.sendLine(c, line);
        notifyPeers(s, c, line);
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

static void helpBot(Server &s, Client &c, const std::string &text) {
    std::string answer = "Commands: help, ping, whoami, echo <text>";
    std::string command = uppercase(text);
    if (command == "PING")
        answer = "Pong!";
    else if (command == "WHOAMI")
        answer = c.prefix();
    else if (command.compare(0, 5, "ECHO ") == 0)
        answer = "Echo: " + text.substr(5);
    s.sendLine(c, ":HelpBot!bot@" + s.name + " PRIVMSG " + c.nick + " :" + answer);
}

static void sendToChannel(Server &server, Client &sender, const std::string &target,
                          const std::string &line, bool isNotice)
{
    Channel *channel = server.findChannel(target);
    if (channel && isMember(*channel, sender))
        broadcast(server, *channel, line, &sender);
    else if (!isNotice && !channel)
        reply(server, sender, ERR_NOSUCHCHANNEL, target + " :No such channel");
    else if (!isNotice)
        reply(server, sender, ERR_CANNOTSENDTOCHAN, target + " :Cannot send to channel");
}

static void sendToUser(Server &server, Client &sender, const std::string &target,
                       const std::string &line, bool isNotice)
{
    Client *recipient = server.findClient(target);
    if (recipient && recipient->registered)
        server.sendLine(*recipient, line);
    else if (!isNotice)
        reply(server, sender, ERR_NOSUCHNICK, target + " :No such nick");
}

static void message(Server &server, Client &sender, const Params &params, bool isNotice)
{
    // IRC forbids automatic replies to NOTICE, including errors.
    if (params.empty() || params[0].find_first_not_of(',') == std::string::npos)
    {
        if (!isNotice)
            reply(server, sender, ERR_NORECIPIENT, ":No recipient given (PRIVMSG)");
        return;
    }
    if (params.size() < 2 || params[1].empty())
    {
        if (!isNotice)
            reply(server, sender, ERR_NOTEXTTOSEND, ":No text to send");
        return;
    }

    std::istringstream targets(params[0]);
    const std::string &text = params[1];
    const std::string command = isNotice ? " NOTICE " : " PRIVMSG ";
    const std::string prefix = ":" + sender.prefix() + command;
    std::string target;
    while (!sender.closing && std::getline(targets, target, ','))
    {
        if (target.empty())
            continue;
        std::string line = prefix + target + " :" + text;
        if (target[0] == '#' || target[0] == '&')
            sendToChannel(server, sender, target, line, isNotice);
        else if (uppercase(target) == "HELPBOT")
        {
            if (!isNotice)
                helpBot(server, sender, text);
        }
        else
            sendToUser(server, sender, target, line, isNotice);
    }
}

static void privmsg(Server &s, Client &c, const Params &p) {
    message(s, c, p, false);
}

static void notice(Server &s, Client &c, const Params &p) {
    message(s, c, p, true);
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
    if (!c.registered && (sub == "LS" || sub == "REQ"))
        c.negotiating = true;
    if (sub == "END") {
        c.negotiating = false;
        return welcome(s, c);
    }
    if (sub == "LS" || sub == "LIST")
        s.sendLine(c, prefix + " " + sub + " :");
    else if (sub == "REQ")
        s.sendLine(c, prefix + " NAK :" + (p.size() > 1 ? p[1] : ""));
}

typedef void (*CommandHandler)(Server &, Client &, const Params &);

struct Command {
    const char *name;
    CommandHandler handler;
    bool beforeRegistration;
};

void dispatch(Server &s, Client &c, const std::string &line) {
    static const Command table[] = {
        {"PASS", pass, true}, {"NICK", nick, true}, {"USER", user, true},
        {"CAP", cap, true}, {"PING", ping, true}, {"QUIT", quit, true},
        {"PONG", pong, false}, {"PRIVMSG", privmsg, false},
        {"NOTICE", notice, false}, {"WHO", cmdWho, false},
        {"JOIN", cmdJoin, false}, {"PART", cmdPart, false}, {"NAMES", cmdNames, false},
        {"TOPIC", cmdTopic, false}, {"KICK", cmdKick, false},
        {"INVITE", cmdInvite, false}, {"MODE", cmdMode, false}
    };
    const size_t commandCount = sizeof(table) / sizeof(table[0]);
    Message message = parseLine(line);
    if (message.command.empty())
        return;
    for (size_t i = 0; i < commandCount; ++i)
    {
        const Command &command = table[i];
        if (message.command != command.name)
            continue;
        if (!c.registered && !command.beforeRegistration)
            break;
        command.handler(s, c, message.params);
        return;
    }
    if (!c.registered)
        reply(s, c, ERR_NOTREGISTERED, ":You have not registered");
    else
        reply(s, c, ERR_UNKNOWNCOMMAND, message.command + " :Unknown command");
}
