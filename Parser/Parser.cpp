#include "Parser.hpp"
#include <sstream>

std::string uppercase(std::string text) {
    for (size_t i = 0; i < text.size(); ++i)
        if (text[i] >= 'a' && text[i] <= 'z')
            text[i] -= 'a' - 'A';
    return text;
}

static void skipSpaces(std::istringstream &input)
{
    while (input.peek() == ' ')
        input.get();
}

Message parseLine(const std::string &line)
{
    Message message;
    std::istringstream input(line);

    skipSpaces(input);
    if (input.peek() == ':')
    {
        input.get();
        std::getline(input, message.prefix, ' ');
        skipSpaces(input);
    }
    std::getline(input, message.command, ' ');
    message.command = uppercase(message.command);

    skipSpaces(input);
    while (input.good())
    {
        std::string param;
        // Everything after ':' is one parameter, even an empty topic.
        if (input.peek() == ':')
        {
            input.get();
            std::getline(input, param);
            message.params.push_back(param);
            break;
        }
        std::getline(input, param, ' ');
        message.params.push_back(param);
        skipSpaces(input);
    }
    return message;
}
