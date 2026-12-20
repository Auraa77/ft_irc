#ifndef CHANNEL_HPP
# define CHANNEL_HPP

#include <list>
#include <set>
#include <string>

class Client;

class Channel {
public:
    struct Member {
        Member(Client &c, bool op) : client(&c), isOp(op) {}
        Client *client;
        bool isOp;
    };
    typedef std::list<Member> Members;

    Channel();
    bool isOperator(const Client &c) const;
    Member *findMember(const Client &c);
    Client *remove(Client &c);

    std::string name, topic, key;
    bool inviteOnly, topicLocked;
    unsigned int limit;
    Members members;
    std::set<Client *> invited;
};


#endif
