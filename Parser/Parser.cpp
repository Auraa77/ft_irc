#include "Parser.hpp"

std::string uppercase(std::string text) {
    for (size_t i = 0; i < text.size(); ++i)
        if (text[i] >= 'a' && text[i] <= 'z')
            text[i] -= 'a' - 'A';
    return text;
}

Message parseLine(const std::string &line) {
    Message msg;
    size_t pos = line.find_first_not_of(' ');
    if (pos != std::string::npos && line[pos] == ':') {
        size_t end = line.find(' ', pos);
        msg.prefix = line.substr(pos + 1, end - pos - 1);
        pos = line.find_first_not_of(' ', end);
    }
    if (pos == std::string::npos)
        return msg;
    size_t end = line.find(' ', pos);
    msg.command = uppercase(line.substr(pos, end - pos));
    while ((pos = line.find_first_not_of(' ', end)) != std::string::npos) {
        if (line[pos] == ':') {
            msg.params.push_back(line.substr(pos + 1));
            break;
        }
        end = line.find(' ', pos);
        msg.params.push_back(line.substr(pos, end - pos));
    }
    return msg;
}
