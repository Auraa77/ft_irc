#ifndef CLIENT_HPP
#define CLIENT_HPP

#include <cstddef>
#include <list>
#include <string>

class Client {
public:
    Client(int socketFd, const std::string &address);
    std::string prefix() const;

    int fd;
    std::string host, nick, username, realname;
    bool passOk, registered, closing, negotiating;
    std::string input, output, quitReason;
    // Sealed chunks precede the writable tail in output.
    std::list<std::string> chunks;
    std::size_t outputOffset, pending;
};

#endif
