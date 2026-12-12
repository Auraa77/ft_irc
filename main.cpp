#include "Server/Server.hpp"
#include <iostream>

static unsigned short parsePort(const char *s) {
    unsigned int port = 0;
    while (*s) {
        if (*s < '0' || *s > '9')
            return 0;
        port = port * 10 + (*s++ - '0');
        if (port > 65535)
            return 0;
    }
    return port;
}

int main(int argc, char **argv) {
    unsigned short port = argc == 3 ? parsePort(argv[1]) : 0;
    if (!port || !argv[2][0]) {
        std::cerr << "Usage: ./ircserv <port 1-65535> <nonempty password>\n";
        return 1;
    }
    try {
        Server server(port, argv[2]);
        server.run();
    } catch (const std::exception &e) {
        std::cerr << "ircserv: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
