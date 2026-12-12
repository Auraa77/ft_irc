#ifndef PARSER_HPP
#define PARSER_HPP

#include <string>
#include <vector>

typedef std::vector<std::string> Params;
struct Message {
    std::string prefix, command;
    Params params;
};

std::string uppercase(std::string text);
Message parseLine(const std::string &line);

#endif
