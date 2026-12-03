#include "CommandsA.hpp"
#include "Replies.hpp"
#include "Channel.hpp"
#include <set>
#include <ctime>
#include <cctype>

// Envoie le message de bienvenue a partir du moment ou mdp, pseudo et USER sont recus
static void welcomingVolley(Server& server, Client& client)
{
	//isRegistered empeche un envoi double du message
	if(client.canRegister() && !client.isRegistered())
	{
		client.enqueue(RPL_WELCOME(client.getNick(), client.getPrefix()));
		client.enqueue(RPL_YOURHOST(client.getNick()));
		client.enqueue(RPL_CREATED(client.getNick(), server.getCreationTime()));
		client.enqueue(RPL_MYINFO(client.getNick()));
		client.enqueue(ERR_NOMOTD(client.getNick()));
		client.setRegistered(true);
	}
}

// Verifie que le pseudo respecte les regles IRC
static bool isValidNick(std::string const& name)
{
	if(name.empty() || name.size() > 9)
		return false;
	std::string specialChar = "[]\\`_^{}|"; //autorise partout
	std::string banningChar = " ,*?!@#&:\r\n"; //interdit partout
	if(!isalpha(static_cast<unsigned char>(name[0])) && (specialChar.find(name[0]) ==  std::string::npos))
		return false;
	for(size_t i = 1; i < name.size(); i++)
	{
		if(banningChar.find(name[i]) != std::string::npos)
			return false;
		else if(!isalnum(static_cast<unsigned char>(name[i])) && (specialChar.find(name[i]) ==  std::string::npos) && name[i] != '-')
			return false;
	}
	return true;
}

void cmdCap(Server& server, Client& client, const Message& msg)
{
	(void) server;
	// CAP LS : on repond une liste vide, sans options avancees
	// CAP END et le reste : rien a faire
	if(!msg.params.empty() && msg.params[0] == "LS")
		client.enqueue(":" + SERVER_NAME + " CAP * LS :");
}

void cmdPass(Server& server, Client& client, const Message& msg)
{
	if(msg.params.empty())
		client.enqueue(ERR_NEEDMOREPARAMS(client.getNick(), msg.command));
	else if(client.isRegistered())
		client.enqueue(ERR_ALREADYREGISTRED(client.getNick()));
	else if(msg.params[0] != server.getPassword())
	{
		// Message d'erreur part avant la deconnexion
		client.enqueue(ERR_PASSWDMISMATCH(client.getNick()));
		client.requestDisconnect("Wrong password");
	}
	else
		client.setPass(true); // Mdp ok, on le note sans rien repondre
	welcomingVolley(server, client);
}

void cmdNick(Server& server, Client& client, const Message& msg)
{
	if(msg.params.empty())
		client.enqueue(ERR_NONICKNAMEGIVEN(client.getNick()));
	else if(!isValidNick(msg.params[0]))
		client.enqueue(ERR_ERRONEUSNICKNAME(client.getNick(), msg.params[0]));
	// deja pris, on peut changer "alice" par "Alice" sans probleme
	else if(server.getClientByNick(msg.params[0]) != NULL && server.getClientByNick(msg.params[0]) != &client)
		client.enqueue(ERR_NICKNAMEINUSE(client.getNick(), msg.params[0]));
	else if(!client.isRegistered())
		client.setNick(msg.params[0]);
	else
	{
		// changement de pseudo
		std::string message = ':' + client.getPrefix() + " NICK :" + msg.params[0];
		client.setNick(msg.params[0]);
		// message pour tous ceux qui partagent un salon avec lui et lui-meme : set pour eviter un doublon
		std::set<Client*> recipients;
		for(std::set<std::string>::const_iterator t = client.getJoinedChannels().begin(); t != client.getJoinedChannels().end(); ++t)
		{
			Channel* addr = server.getChannel(*t);
			if(addr)
				recipients.insert(addr->getMembers().begin(), addr->getMembers().end());
		}
		recipients.insert(&client);
		for(std::set<Client*>::iterator it = recipients.begin(); it != recipients.end(); ++it)
			(*it)->enqueue(message);
	}
	welcomingVolley(server, client);
}

void cmdUser(Server& server, Client& client, const Message& msg)
{
	if(msg.params.size() < 4)
		client.enqueue(ERR_NEEDMOREPARAMS(client.getNick(), msg.command));
	else if(client.isRegistered())
		client.enqueue(ERR_ALREADYREGISTRED(client.getNick()));
	else
	{
		client.setUser(msg.params[0]);
		client.setRealName(msg.params[3]);
	}
	welcomingVolley(server, client);
}

void cmdPing(Server& server, Client& client, const Message& msg)
{
	(void) server;
	// on renvoie le meme texte, pour que le client reconnaisse la reponse
	if(!msg.params.empty())
		client.enqueue(':' + SERVER_NAME + " PONG :" + msg.params[0]);
}

void cmdPong(Server& server, Client& client, const Message& msg)
{
	(void) server;
	(void) msg;
	// le client a repondu au PING : il est toujours la 
	client.setLastActivity(time(NULL));
	client.setPingPending(false);
}

void cmdQuit(Server& server, Client& client, const Message& msg)
{
	(void) server;
	// on ne coupe pas tout de suite : le client est marque, 
	// et le menage de fin de tour s'occupe de le faire partir
	if(!msg.params.empty())
		client.requestDisconnect(msg.params[0]);
	else
		client.requestDisconnect("Client Quit");
}