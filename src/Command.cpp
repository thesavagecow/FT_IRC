#include "Command.hpp"
#include "Client.hpp"
#include "Replies.hpp"
#include <map> // création d'un map pour lier le nom de la command exemple "JOIN" à la fonction correspondante par exemple "cmdJoin"

void cmdJoin(Server &server, Client &client, Message const &msg) {
    client.enqueue(ERR_UNKNOWNCOMMAND(client.getNick(), msg.command));
    (void)server;
}

void cmdPart(Server &server, Client &client, Message const &msg) {
    client.enqueue(ERR_UNKNOWNCOMMAND(client.getNick(), msg.command));
    (void)server;
}

void cmdPrivmsg(Server &server, Client &client, Message const &msg) {
    client.enqueue(ERR_UNKNOWNCOMMAND(client.getNick(), msg.command));
    (void)server;
}

void cmdNotice(Server &server, Client &client, Message const &msg) {
    client.enqueue(ERR_UNKNOWNCOMMAND(client.getNick(), msg.command));
    (void)server;
}

void cmdNames(Server &server, Client &client, Message const &msg) {
    client.enqueue(ERR_UNKNOWNCOMMAND(client.getNick(), msg.command));
    (void)server;
}

void cmdList(Server &server, Client &client, Message const &msg) {
    client.enqueue(ERR_UNKNOWNCOMMAND(client.getNick(), msg.command));
    (void)server; 
}

void cmdTopic(Server &server, Client &client, Message const &msg) {
    client.enqueue(ERR_UNKNOWNCOMMAND(client.getNick(), msg.command));
    (void)server;
}

void cmdKick(Server &server, Client &client, Message const &msg) {
    client.enqueue(ERR_UNKNOWNCOMMAND(client.getNick(), msg.command));
    (void)server;
}

void cmdInvite(Server &server, Client &client, Message const &msg) {
    client.enqueue(ERR_UNKNOWNCOMMAND(client.getNick(), msg.command));
    (void)server;
}

void cmdMode(Server &server, Client &client, Message const &msg) {
    client.enqueue(ERR_UNKNOWNCOMMAND(client.getNick(), msg.command));
    (void)server;
}

// création de la map
static std::map<std::string, CommandHandler> buildCommandMap() {
    std::map<std::string, CommandHandler> commands;

    commands["JOIN"] = cmdJoin;
    commands["PART"] = cmdPart;
    commands["PRIVMSG"] = cmdPrivmsg;
    commands["NOTICE"] = cmdNotice;
    commands["NAMES"] = cmdNames;
    commands["LIST"] = cmdList;
    commands["TOPIC"] = cmdTopic;
    commands["KICK"] = cmdKick;
    commands["INVITE"] = cmdInvite;
    commands["MODE"] = cmdMode;

    return commands;
}

// commmandes avant inscription, que JU va faire ne pas oublier de les ajouter dans ma map, attention il faut que ses fonctions aient la même signature que moi
static bool commandAuthorizeBeforeRegistration(std::string const &cmd) {
    if (cmd == "CAP" || cmd == "PASS" || cmd == "NICK" || cmd == "USER" || cmd == "QUIT")
        return true;
    return false;
}

void dispatch(Server &server, Client &client, Message const &msg) {
    static const std::map<std::string, CommandHandler> commands = buildCommandMap();
    if (msg.command.empty())
        return;
    std::map<std::string, CommandHandler>::const_iterator it = commands.find(msg.command);
    if (it == commands.end())
    {
        client.enqueue(ERR_UNKNOWNCOMMAND(client.getNick(), msg.command));
        return ;
    }
    if (!client.isRegistered() && !commandAuthorizeBeforeRegistration(msg.command))
    {
        client.enqueue(ERR_NOTREGISTERED(client.getNick()));
        return ;
    }      
    it->second(server, client, msg);  
}
