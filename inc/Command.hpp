#ifndef COMMAND_HPP
# define COMMAND_HPP

# include <string>
# include <vector>

class Server;
class Client;

struct Message {
    std::string                 prefix;
    std::string                 command;
    std::vector<std::string>    params;
};

typedef void (*CommandHandler)(Server &server, Client &client, Message const &msg); // la forme de toutes les commandes

void cmdJoin(Server &server, Client &client, Message const &msg);
void cmdPart(Server &server, Client &client, Message const &msg);
void cmdPrivmsg(Server &server, Client &client, Message const &msg);
void cmdNotice(Server &server, Client &client, Message const &msg);
void cmdNames(Server &server, Client &client, Message const &msg);
void cmdList(Server &server, Client &client, Message const &msg);
void cmdTopic(Server &server, Client &client, Message const &msg);
void cmdKick(Server &server, Client &client, Message const &msg);
void cmdInvite(Server &server, Client &client, Message const &msg);
void cmdMode(Server &server, Client &client, Message const &msg);

void dispatch(Server &server, Client &client, Message const &msg);

#endif