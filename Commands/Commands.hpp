#ifndef COMMANDS_HPP
#define COMMANDS_HPP

#include "../Server/Server.hpp"
#include "../Parser/Parser.hpp"

void dispatch(Server &, Client &, const std::string &line);

// Channel commands and lifecycle hooks.
void cmdJoin(Server &, Client &, const Params &);
void cmdPart(Server &, Client &, const Params &);
void cmdNames(Server &, Client &, const Params &);
void cmdWho(Server &, Client &, const Params &);
void cmdTopic(Server &, Client &, const Params &);
void cmdKick(Server &, Client &, const Params &);
void cmdInvite(Server &, Client &, const Params &);
void cmdMode(Server &, Client &, const Params &);
bool isMember(const Channel &, const Client &);
void broadcast(Server &, Channel &, const std::string &line, const Client *except);
void notifyPeers(Server &, Client &, const std::string &line);
void cleanupChannels(Server &, Client &);
void forgetClient(Server &, Client &);

#endif
