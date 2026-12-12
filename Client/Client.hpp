#ifndef CLIENT_HPP
#define CLIENT_HPP

#include <string>

class Client {
public:
    Client(int socketFd, const std::string &address);
    std::string prefix() const;

    int fd;
    std::string host, nick, username, realname;
    bool passOk, registered, closing;
    std::string input, output, quitReason;
};

#endif
