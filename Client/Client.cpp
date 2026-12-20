#include "Client.hpp"

Client::Client(int socketFd, const std::string &address)
    : fd(socketFd), host(address), passOk(false), registered(false), closing(false),
      negotiating(false), outputOffset(0), pending(0) {}

std::string Client::prefix() const {
    return nick + "!" + username + "@" + host;
}
