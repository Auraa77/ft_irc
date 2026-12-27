#include "../Commands/Commands.hpp"
#include "../Commands/Replies.hpp"
#include <climits>
#include <sstream>

static void showModes(Server &s, Client &c, const Channel &room) {
    std::string flags = "+";
    std::ostringstream args;
    if (room.inviteOnly)
        flags += 'i';
    if (room.topicLocked)
        flags += 't';
    if (!room.key.empty()) {
        flags += 'k';
        args << ' ' << (isMember(room, c) ? room.key : "*");
    }
    if (room.limit) {
        flags += 'l';
        args << ' ' << room.limit;
    }
    reply(s, c, RPL_CHANNELMODEIS, room.name + " " + flags + args.str());
}

static unsigned int parseLimit(const std::string &arg) {
    unsigned int value = 0;
    for (size_t i = 0; i < arg.size(); ++i) {
        if (arg[i] < '0' || arg[i] > '9')
            return 0;
        unsigned int digit = arg[i] - '0';
        if (value > (UINT_MAX - digit) / 10)
            return 0;
        value = value * 10 + digit;
    }
    return value;
}

// ERR_INVALIDMODEPARAM is outside the range of the shared Numeric enum.
static void invalidParam(Server &s, Client &c, const Channel &room, const std::string &text) {
    s.sendLine(c, ":" + s.name + " 696 " + c.nick + " " + room.name + " " + text);
}

static bool changeOp(Server &s, Client &c, Channel &room, bool add, std::string &nick) {
    Client *target = s.findClient(nick);
    if (!target || !target->registered) {
        reply(s, c, ERR_NOSUCHNICK, nick + " :No such nick");
        return false;
    }
    Channel::Member *member = room.findMember(*target);
    if (!member) {
        reply(s, c, ERR_USERNOTINCHANNEL, nick + " " + room.name + " :They aren't on that channel");
        return false;
    }
    if (member->isOp == add)
        return false;
    member->isOp = add;
    nick = target->nick;
    return true;
}

static bool needsArgument(char mode, bool add)
{
    if (mode == 'o')
        return true;
    return add && (mode == 'k' || mode == 'l');
}

// Reserve mandatory arguments for later flags when -k omits its key.
static size_t requiredArgs(const std::string &flags, size_t start, bool add) {
    size_t count = 0;
    for (size_t i = start; i < flags.size(); ++i) {
        char mode = flags[i];
        if (mode == '+' || mode == '-')
            add = mode == '+';
        else if (needsArgument(mode, add))
            ++count;
    }
    return count;
}

static bool changeKey(Server &server, Client &client, Channel &room, bool add, std::string &key)
{
    if (add && (key.size() > 64 || key[0] == ':' || key.find_first_of(" ,\t") != std::string::npos))
    {
        invalidParam(server, client, room, "k * :Invalid channel key");
        return false;
    }
    if (room.key == key)
        return false;
    room.key = key;
    if (!add)
        key = "*";
    return true;
}

static bool changeLimit(Server &server, Client &client, Channel &room, bool add, const std::string &arg)
{
    unsigned int limit = parseLimit(arg);
    if (add && limit == 0)
    {
        invalidParam(server, client, room, "l " + arg + " :Invalid channel limit");
        return false;
    }
    if (room.limit == limit)
        return false;
    room.limit = limit;
    return true;
}

// Only announce modes that actually changed the channel.
static bool applyMode(Server &server, Client &client, Channel &room,
                      char mode, bool add, std::string &arg)
{
    switch (mode)
    {
        case 'i':
            if (room.inviteOnly == add)
                return false;
            room.inviteOnly = add;
            return true;
        case 't':
            if (room.topicLocked == add)
                return false;
            room.topicLocked = add;
            return true;
        case 'k': return changeKey(server, client, room, add, arg);
        case 'l': return changeLimit(server, client, room, add, arg);
        case 'o': return changeOp(server, client, room, add, arg);
        default:
            reply(server, client, ERR_UNKNOWNMODE, std::string(1, mode) + " :is unknown mode char to me");
            return false;
    }
}

void cmdMode(Server &s, Client &c, const Params &p)
{
    if (p.empty() || p[0].empty())
        return reply(s, c, ERR_NEEDMOREPARAMS, "MODE :Not enough parameters");
    if (uppercase(p[0]) == uppercase(c.nick))
        return reply(s, c, RPL_UMODEIS, "+");
    Channel *room = s.findChannel(p[0]);
    if (!room)
        return reply(s, c, ERR_NOSUCHCHANNEL, p[0] + " :No such channel");
    if (p.size() == 1 || p[1].empty())
        return showModes(s, c, *room);
    if (p.size() == 2 && (p[1] == "b" || p[1] == "+b"))
        return reply(s, c, RPL_ENDOFBANLIST, room->name + " :End of channel ban list");
    if (!isMember(*room, c))
        return reply(s, c, ERR_NOTONCHANNEL, room->name + " :You're not on that channel");
    if (!room->isOperator(c))
        return reply(s, c, ERR_CHANOPRIVSNEEDED, room->name + " :You're not channel operator");

    bool add = true;
    char sign = 0;
    const std::string prefix = ":" + c.prefix() + " MODE " + room->name + " ";
    std::string changes, args;
    // MODE #room +kl secret 10: read the flags and their arguments separately.
    const std::string &flags = p[1];
    size_t next = 2;
    for (size_t i = 0; i < flags.size() && !c.closing; ++i)
    {
        char mode = flags[i];
        if (mode == '+' || mode == '-')
        {
            add = mode == '+';
            continue;
        }
        std::string arg;
        if (needsArgument(mode, add))
        {
            if (next == p.size() || p[next].empty())
            {
                reply(s, c, ERR_NEEDMOREPARAMS, "MODE :Not enough parameters");
                break;
            }
            arg = p[next++];
        }
        else if (mode == 'k' && !add)
        {
            // In -k+o Bob, Bob belongs to +o, not to the optional -k key.
            if (p.size() - next > requiredArgs(flags, i + 1, add))
                ++next;
        }
        if (!applyMode(s, c, *room, mode, add, arg))
            continue;

        // Reserve space for the sign, mode letter and argument separator.
        size_t length = prefix.size() + changes.size() + args.size() + 3 + arg.size();
        if (length > 510 && !changes.empty())
        {
            broadcast(s, *room, prefix + changes + args, NULL);
            changes.clear();
            args.clear();
            sign = 0;
        }
        char newSign = add ? '+' : '-';
        if (sign != newSign)
        {
            sign = newSign;
            changes += sign;
        }
        changes += mode;
        if (!arg.empty())
            args += " " + arg;
    }
    if (!changes.empty())
        broadcast(s, *room, prefix + changes + args, NULL);
}
