#include "../Commands/Commands.hpp"

// Replace each placeholder when its implementation is ready.
void cmdJoin(Server &, Client &, const Params &) {}
void cmdPart(Server &, Client &, const Params &) {}
void cmdNames(Server &, Client &, const Params &) {}
void cmdTopic(Server &, Client &, const Params &) {}
void cmdKick(Server &, Client &, const Params &) {}
void cmdInvite(Server &, Client &, const Params &) {}
void cmdMode(Server &, Client &, const Params &) {}
bool isMember(const Channel &, const Client &) { return false; }
void broadcast(Server &, Channel &, const std::string &, const Client *) {}
void cleanupChannels(Server &, Client &) {}
