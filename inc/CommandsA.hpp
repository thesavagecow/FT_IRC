#pragma once
#include "Server.hpp"
#include "Client.hpp"
#include "Parser.hpp"

/// @brief le client demande quelles options avancees propose le server (chez nous aucune)
/// @param server liste des clients, mdp, salons, etc.. 
/// @param client le client qui a envoye la cmd, a qui on repond
/// @param msg la cmd recue, decoupee en morceaux 
void cmdCap(Server& server, Client& client, const Message& msg);

/// @brief le client donne le mdp du server
void cmdPass(Server& server, Client& client, const Message& msg);

/// @brief le client choisit son pseudo ou en change
void cmdNick(Server& server, Client& client, const Message& msg);

/// @brief le client donne son nom d'utilisateur et son nom reel
void cmdUser(Server& server, Client& client, const Message& msg);

/// @brief le client verifie que le serveur repond toujours
void cmdPing(Server& server, Client& client, const Message& msg);

/// @brief le client repond a notre ping, il est toujours ok
void cmdPong(Server& server, Client& client, const Message& msg);

/// @brief le client veut se deco 
void cmdQuit(Server& server, Client& client, const Message& msg);