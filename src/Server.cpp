#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <fcntl.h>
#include <stdexcept>
#include <cstring>
#include <unistd.h>
#include <poll.h>
#include <iostream>
#include "Server.hpp"
#include "Client.hpp"
#include "Utils.hpp"
#include <ctime>

#define TIME -1


Server::Server(int port, std::string password) : openFD_(-1), port_(port), password_(password) 
{
	std::time_t now = std::time(NULL);
	serverTime_ = std::ctime(&now);
	std::string::size_type pos = serverTime_.find('\n');
	if(pos != std::string::npos)
		serverTime_.erase(pos, 1);
}

//Raccroche le telephone principal 
//et efface son numero(-1) pour qu'on ne puisse jamais raccrocher deux fois la meme ligne
void Server::closeListenFd()
{
	close(openFD_);
	openFD_ = -1;
}

//Installe le tel principal du standard, celui qui prend les nouveaux appels
//Chaque echec raccroche avant de donner l'erreur
void Server::connectSocket()
{
	// Demande au systeme de creer un telephone. 
	// Il me donne un numero (fd) qui sert a designer ce telephone. 
	// Brancher nul part.
	openFD_ = socket(AF_INET6, SOCK_STREAM, 0);
	if(openFD_ < 0)
		throw std::runtime_error("socket failed");
	int yes = 1;
	//Recupere la meme ligne tout de suite apres avoir raccroche.(quand on relance le serveur)
	if(setsockopt(openFD_, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) < 0)
	{
		closeListenFd();
		throw std::runtime_error("setsockopt() failed");
	}
	//Le tel ne fait jamais attendre. Si rien a faire, il rend la main direct
	if(fcntl(openFD_, F_SETFL, O_NONBLOCK) < 0)
	{
		closeListenFd();
		throw std::runtime_error("fcntl() failed");
	}
	struct sockaddr_in6 myAddr;
	memset(&myAddr, 0, sizeof(myAddr));
	// formulaire a remplir pour dire ou brancher mon telephone. 
	// Trois infos, type de reseau IPv4/v6, l'adresse de la machine et le port. 
	// Le memset efface la formulaire avant de la remplir.
	myAddr.sin6_family = AF_INET6;
	// hton* reecrit les nomnres dans le sens du reseau avant de les mettre dans la formulaire.
	// Car c'est comme une date 22/10/2026 ou 2026/10/22, deux ecritures ok mais il faut harmoniser
	// Le reseau a une ecriture mais peut-etre as la meme que la machine.
	myAddr.sin6_addr = in6addr_any;
	myAddr.sin6_port = htons(port_);
	// Branche le telephone selon la formulaire. 
	// Le cast sockaddr existe car bind accepte les formulaires de plusieurs formats.
	if(bind(openFD_, (const struct sockaddr *)&myAddr, sizeof(myAddr)) < 0)
	{
		closeListenFd();
		throw std::runtime_error("bind failed");
	}
	// Ouverture de ma ligne pour recevoir les appels exterieurs
	// SOMAXCONN represente la taille max de la file des connexions en attente dans le systeme.
	if(listen(openFD_, SOMAXCONN) < 0)
	{
		closeListenFd();
		throw std::runtime_error("listen failed");
	}
}

//Decroche un appel en attente. Le systeme cree une ligne dedie a cet appelant, avec son propre num,
//pendant que el tel principal continue de sonner pour les suivants.
//Si l'appel rate, on ignore car le standard s'arrete jamais pour un seul appel
void Server::acceptNewClient()
{
	struct sockaddr_in6 newAddr;
	socklen_t len = sizeof(newAddr);
	memset(&newAddr, 0, sizeof(newAddr));
	int newSocket = accept(openFD_, (struct sockaddr *)&newAddr, &len);
	if(newSocket < 0)
		return;
	if(fcntl(newSocket, F_SETFL, O_NONBLOCK) < 0)
	{
		close(newSocket);
		return;
	}
	char ip[INET6_ADDRSTRLEN];
	if(inet_ntop(AF_INET6, &newAddr.sin6_addr, ip, sizeof(ip)) != NULL)
		addClient(newSocket, ip);
	else
		close(newSocket);
}

//Seule porte d'entree pour un nouvel appelant. On cree sa fiche, on la range dans l'annuaire(client_)
// et on ajoute son voyant au tableau(pollFds_)
void Server::addClient(int fd, const std::string& ipAddress)
{
	Client* newClient = new Client(fd, ipAddress);
	clients_[fd] = newClient;
	struct pollfd newPfd;
	newPfd.fd = fd;
	newPfd.events = POLLIN;
	newPfd.revents = 0;
	pollFds_.push_back(newPfd);
}

//Seule porte de sortie d'un appelant. 
void Server::removeClient(int fd)
{
	close(fd);
	delete(clients_[fd]);
	clients_.erase(fd);
	for(size_t i = 0; i < pollFds_.size(); i++)
		if(pollFds_[i].fd == fd)
		{
			pollFds_.erase(pollFds_.begin() + i);
			break;
		}
}

//Menage de fin de tour. On note les appelants marques pour etre raccroches et on les retire un par un
void Server::cleanDisconnected()
{
	std::vector<int> localList;
	for(size_t i = 1; i < pollFds_.size(); i++)
		if(clients_[pollFds_[i].fd]->isToDisconnect())
		{
			if(!clients_[pollFds_[i].fd]->hasDataToSend())
				localList.push_back(pollFds_[i].fd);
			else if(clients_[pollFds_[i].fd]->hasNote())
				localList.push_back(pollFds_[i].fd);
			else
				clients_[pollFds_[i].fd]->setNote(true);
		}
	for(size_t j = 0; j < localList.size(); j++)
		disconnectClient(localList[j]);
}

//Avant d'endormir le standard, on regle chaque voyant. On voit si on peut lui parler si on a un truc a lui dire
//et s'il parle encore lui
void Server::buildPollArray()
{
	for(size_t i = 1; i < pollFds_.size(); i++)
	{
		pollFds_[i].events = POLLIN;
		pollFds_[i].revents = 0;
		if(clients_[pollFds_[i].fd]->hasDataToSend())
			pollFds_[i].events |= POLLOUT;
		if(clients_[pollFds_[i].fd]->isToDisconnect())
			pollFds_[i].events = POLLOUT;
	}
}

//Diriger selon le type d'evenement
void Server::handleEvent(size_t index)
{
	//Est-ce que le voyant du tel principal est allume ?
	if(index == 0)
	{
		//Si oui, il est allume. Un appel attend, on decroche.
		if(pollFds_[index].revents & POLLIN)
			acceptNewClient();
		//Allume ou pas, il a termine avec ce voyant. On s'arrete la 
		return;
	}
	//Cet appelant parle ?
	if(pollFds_[index].revents & POLLIN)
		//Si oui, il ecoute.
		handleRead(pollFds_[index].fd);
	//On peut parler a l'appelant ? 
	if(pollFds_[index].revents & POLLOUT)
		//Si oui, on lui envoit ce qui attend dans son tampon de sortie
		handleWrite(pollFds_[index].fd);
	//La ligne de l'appelant a un probleme ?
	if((pollFds_[index].revents & POLLHUP) || (pollFds_[index].revents & POLLERR) || (pollFds_[index].revents & POLLNVAL))
		//Il note que l'appelant doit etre raccroche a la fin du tour et il s'arrete la
		clients_[pollFds_[index].fd]->requestDisconnect("Connection lost");
}

//Le standard. Devant lui, un tableau de voyant, un par ligne(le principal en first et un par appel). 
//Il dort jusqu'a qu'un voyant s'allume, traite ce qui se passe et se rendort tant que l'interrupteur principal n'est pas eteint.
void Server::pollLoop()
{
	struct pollfd pfd;
	pfd.fd = openFD_;
	pfd.events = POLLIN;
	pfd.revents = 0;
	//premnier voyant, telephone principal
	pollFds_.push_back(pfd);

	while(!g_signal_status)
	{
		buildPollArray();
		//standard endormi
		int res = poll(&pollFds_[0], pollFds_.size(), TIME);
		if(res < 0)
			break;
		//on passe sur les voyants des appels deja en ligne et du telephone principal
		for(size_t i = 0; i < pollFds_.size(); i++)
			handleEvent(i);
		cleanDisconnected();
	}
}

void Server::handleRead(int fd)
{
	char buf[512];
	ssize_t nbytes = recv(fd, buf, sizeof(buf), 0);
	if(nbytes <= 0)
	{
		clients_[fd]->requestDisconnect("Connection closed");
		return;
	}
	clients_[fd]->addToEntryBuffer(buf, nbytes);
	processInbuf(clients_[fd]);
}

void Server::processInbuf(Client* client)
{
	std::string newLine;
	while(client->extractLine(newLine))
	{
		client->enqueue(newLine);
		std::cout << newLine << '\n'; 
		if(client->isToDisconnect())
			break;
	}
	if(client->getEntryBufferSize() > 512)
		client->requestDisconnect("Buffer too large");
}

void Server::handleWrite(int fd)
{
	std::string const& msg = clients_[fd]->getExitBuffer();
	ssize_t nbytes = send(fd, msg.c_str(), msg.size(), 0);
	if(nbytes == -1)
	{
		clients_[fd]->requestDisconnect("Write error.");
		return;
	}
	clients_[fd]->removeSentBytes(nbytes);
}

void Server::disconnectClient(int fd)
{
	broadcastQuit(clients_[fd]);
	removeFromAllChannels(clients_[fd]);
	removeClient(fd);
}

void Server::broadcastQuit(Client* client)
{
	std::string message = ':' + client->getPrefix() + " QUIT :" + client->getExitMessage();
	std::set<Client*> recipients;
	for(std::set<std::string>::const_iterator t = client->getChannels().begin(); t != client->getChannels().end(); ++t)
	{
		Channel* addr = getChannel(*t);
		if(addr)
		{
			recipients.insert(addr->getMembers().begin(), addr->getMembers().end());
		}
	}
	recipients.erase(client);
	for(std::set<Client*>::iterator it = recipients.begin(); it != recipients.end(); ++it)
		(*it)->enqueue(message);
}

void Server::removeFromAllChannels(Client* client)
{
	for(std::set<std::string>::const_iterator t = client->getChannels().begin(); t != client->getChannels().end(); ++t)
	{
		Channel* addr = getChannel(*t);
		if(addr)
		{
			addr->removeMember(client);
			if(addr->isEmpty())
				removeChannel(*t);
		}
	}
}

Channel* Server::getChannel(const std::string& name)
{
	std::map<std::string, Channel*>::iterator t = channels_.find(ircToLower(name)) ;
	if(t != channels_.end())
		return t->second;
	return NULL;
}

const std::map<std::string, Channel *> &Server::getChannels() const
{
	return channels_;
}

Client* Server::getClientByNick(const std::string& name)
{
	for(std::map<int, Client*>::iterator t = clients_.begin(); t != clients_.end(); ++t)
	{
		std::string formNick = t->second->getNick();
		if(ircToLower(formNick) == ircToLower(name))
			return t->second;
	}
	return NULL;
}

Channel* Server::createChannel(const std::string& name)
{
	Channel* addr = getChannel(name);
	if(addr)
		return addr;
	Channel* newChannel = new Channel(name);
	channels_[ircToLower(name)] = newChannel;
	return newChannel;
}

void Server::removeChannel(const std::string& name)
{
	std::map<std::string, Channel*>::iterator t = channels_.find(ircToLower(name)) ;
	if(t != channels_.end())
	{
		delete(t->second);
		channels_.erase(t);
	}
}

std::string const& Server::getPassword() const
{
	return password_;
}

std::string const& Server::getTime() const
{
	return serverTime_;
}

Server::~Server() 
{
	for(std::map<int, Client*>::iterator t = clients_.begin(); t != clients_.end(); ++t)
	{
		close(t->first);
		delete(t->second);
	}
	for(std::map<std::string, Channel*>::iterator i = channels_.begin(); i != channels_.end(); ++i)
		delete(i->second);
	clients_.clear();
	channels_.clear();
	pollFds_.clear();
	if(openFD_ != -1)
		closeListenFd();
}