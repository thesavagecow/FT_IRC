#include "Server.hpp"
#include "Replies.hpp"
#include "CommandsB.hpp"
#include "Utils.hpp"

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <unistd.h>
#include <cstring>
#include <ctime>
#include <stdexcept>
#include <iostream>


static const int TIMEOUT_MS = 10000;
static const time_t SILENCE_LIMIT_SEC = 300;
static const size_t MAX_LINE_SIZE = 512;

// Prepare le standard avant de brancher quoi que ce soit
// On note l'heure de mise en service pour la donner aux clients a leurs arrivees.
Server::Server(int port, std::string const& password) : openFD_(-1), port_(port), password_(password) 
{
	std::time_t now = std::time(NULL);
	serverTime_ = std::ctime(&now);
	// ctime termine sa date avec \n donc on l'enleve pour ne pas couper la ligne envoyee
	std::string::size_type pos = serverTime_.find('\n');
	if(pos != std::string::npos)
		serverTime_.erase(pos, 1);
}

// Fermeture du standard (Ctrl+C) : on raccroche toutes les lignes,
// on dechire les fiches et on libere les salons restants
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

// Installe le tel principal du standard, celui qui prend les nouveaux appels
// Chaque echec raccroche avant de donner l'erreur
void Server::connectSocket()
{
	// Demande au systeme de creer un telephone. 
	// Il me donne un numero (fd) qui sert a le designer. 
	openFD_ = socket(AF_INET6, SOCK_STREAM, 0);
	if(openFD_ < 0)
		throw std::runtime_error("socket failed");
	
	// Recupere la meme ligne tout de suite apres avoir raccroche.(quand on relance le serveur)
	int yes = 1;
	if(setsockopt(openFD_, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) < 0)
	{
		closeListenFd();
		throw std::runtime_error("setsockopt() failed");
	}

	// Le tel ne fait jamais attendre. Si rien a faire, il rend la main direct
	if(fcntl(openFD_, F_SETFL, O_NONBLOCK) < 0)
	{
		closeListenFd();
		throw std::runtime_error("fcntl() failed");
	}


	// formulaire de branchement : type de reseau (ici, Ipv6), adresse et port 
	struct sockaddr_in6 myAddr;
	memset(&myAddr, 0, sizeof(myAddr));
	myAddr.sin6_family = AF_INET6;
	myAddr.sin6_addr = in6addr_any; // toutes les adresses de la machine
	myAddr.sin6_port = htons(port_); // numero ecrit dans l'ordre du reseau

	// Branche le telephone selon la formulaire. 
	if(bind(openFD_, (const struct sockaddr *)&myAddr, sizeof(myAddr)) < 0)
	{
		closeListenFd();
		throw std::runtime_error("bind failed");
	}

	// Ouverture de ma ligne pour recevoir les appels exterieurs
	if(listen(openFD_, SOMAXCONN) < 0)
	{
		closeListenFd();
		throw std::runtime_error("listen failed");
	}
}

// Le standard. Devant lui, un tableau de voyant, un par ligne. 
// Il dort jusqu'a qu'un voyant s'allume, traite ce qui se passe et se rendort
// tant que l'interrupteur principal n'est pas eteint.
void Server::pollLoop()
{
	//premier voyant, telephone principal
	struct pollfd pfd;
	pfd.fd = openFD_;
	pfd.events = POLLIN;
	pfd.revents = 0;
	pollFds_.push_back(pfd);

	while(!g_signal_status)
	{
		buildPollArray();
		
		//standard endormi, reveille au plus tard apres TIMOUT_MS
		int res = poll(&pollFds_[0], pollFds_.size(), TIMEOUT_MS);
		if(res < 0)
			break;
		for(size_t i = 0; i < pollFds_.size(); i++)
			handleEvent(i);
		// appelants silencieux : PING apres 30sc, raccroche apres 60sc sans reponse
		for(std::map<int, Client*>::iterator t = clients_.begin(); t != clients_.end(); ++t)
		{
			if((time(NULL) - t->second->getLastActivity()) > SILENCE_LIMIT_SEC && !t->second->isPingPending())
			{
				t->second->enqueue(':' + SERVER_NAME + " PING :" + SERVER_NAME);
				t->second->setPingPending(true);
			}
			else if((time(NULL) - t->second->getLastActivity()) > (SILENCE_LIMIT_SEC * 2))
				t->second->requestDisconnect("Ping timeout");
		}
		cleanDisconnected();
	}
}

// Raccroche le telephone principal et efface son numero(-1)
// pour qu'on ne puisse jamais raccrocher deux fois la meme ligne
void Server::closeListenFd()
{
	close(openFD_);
	openFD_ = -1;
}

// Decroche un appel en attente. Le systeme cree une ligne dedie a cet appelant,
// pendant que el tel principal continue de sonner pour les suivants.
// Si l'appel rate, on ignore car le standard s'arrete jamais pour un seul appel
void Server::acceptNewClient()
{
	struct sockaddr_in6 newAddr;
	socklen_t len = sizeof(newAddr);
	memset(&newAddr, 0, sizeof(newAddr));
	int newSocket = accept(openFD_, (struct sockaddr *)&newAddr, &len);
	if(newSocket < 0)
		return;

	// la nouvelle ligne n'herite pas du non-bloquant : on le remet
	if(fcntl(newSocket, F_SETFL, O_NONBLOCK) < 0)
	{
		close(newSocket);
		return;
	}

	// adresse en texte, pour l'identite pseudo!user@adress
	char ip[INET6_ADDRSTRLEN];
	if(inet_ntop(AF_INET6, &newAddr.sin6_addr, ip, sizeof(ip)) != NULL)
		addClient(newSocket, ip);
	else
		close(newSocket);
}

// Avant d'endormir le standard, on regle chaque voyant. 
// On l'ecoute toujours et on lui parle si on a quelque chose a lui dire 
void Server::buildPollArray()
{
	for(size_t i = 1; i < pollFds_.size(); i++)
	{
		pollFds_[i].events = POLLIN;
		pollFds_[i].revents = 0;
		if(clients_[pollFds_[i].fd]->hasDataToSend())
			pollFds_[i].events |= POLLOUT;
		// appelant en derniere chance : on ne l'ecoute plus, on finit juste de lui parler
		if(clients_[pollFds_[i].fd]->isToDisconnect())
			pollFds_[i].events = POLLOUT;
	}
}

// Diriger selon le type d'evenement
void Server::handleEvent(size_t index)
{
	//Est-ce que le voyant du tel principal est allume ? Si oui, un appel attend, on decroche.
	if(index == 0)
	{ 
		if(pollFds_[index].revents & POLLIN)
			acceptNewClient();
		return;
	}

	//Cet appelant parle ? Si oui, on ecoute
	if(pollFds_[index].revents & POLLIN)
		handleRead(pollFds_[index].fd);

	//On peut parler a l'appelant ? Si oui, on lui envoie ce qui l'attend 
	if(pollFds_[index].revents & POLLOUT)
		handleWrite(pollFds_[index].fd);

	//La ligne de l'appelant a un probleme ? Si oui, on le marque pour raccrocher en fin de tour
	if((pollFds_[index].revents & POLLHUP) || (pollFds_[index].revents & POLLERR) || (pollFds_[index].revents & POLLNVAL))
		clients_[pollFds_[index].fd]->requestDisconnect("Connection lost");
}

// Menage de fin de tour. 
// Pour chaque appelant marque :
// - plus rien a lui dire : on raccroche
// - derniere chance deja donnee : on raccroche quand meme 
// - sinon : on lui laisse une derniere chance
void Server::cleanDisconnected()
{
	std::vector<int> localList;
	for(size_t i = 1; i < pollFds_.size(); i++)
		if(clients_[pollFds_[i].fd]->isToDisconnect())
		{
			if(!clients_[pollFds_[i].fd]->hasDataToSend())
				localList.push_back(pollFds_[i].fd);
			else if(clients_[pollFds_[i].fd]->hasLastChance())
				localList.push_back(pollFds_[i].fd);
			else
				clients_[pollFds_[i].fd]->setLastChance(true);
		}
	for(size_t j = 0; j < localList.size(); j++)
		disconnectClient(localList[j]);
}

// L'appelant parle : on lit ce qui est arrive sur sa ligne
// On ne regarde que el retour de recv, jamais errno
// 0 = il raccroche, negatif = proble> Dans tous les cas on marque
void Server::handleRead(int fd)
{
	char buf[MAX_LINE_SIZE];
	ssize_t nbytes = recv(fd, buf, sizeof(buf), 0);
	if(nbytes <= 0)
	{
		clients_[fd]->requestDisconnect("Connection closed");
		return;
	}
	clients_[fd]->addToEntryBuffer(buf, nbytes);
	processInbuf(clients_[fd]);
}

// Traite chaque ligne complete du tampon d'entree
void Server::processInbuf(Client* client)
{
	std::string newLine;
	while(client->extractLine(newLine))
	{
		// Chaque ligne recue montre qu'il est vivant
		client->setLastActivity(time(NULL));
		client->setPingPending(false);
		dispatch(*this, *client, (parseMessage(newLine))); 
		// Apres un QUIT, on arrete : pas de commande pour un appelant qui part
		if(client->isToDisconnect())
			break;
	}
	if(client->getEntryBufferSize() > MAX_LINE_SIZE)
		client->requestDisconnect("Buffer too large");
}

// On peut parler a l'appelant, on lui envoie ce qu'il attend
// send peut n'envoyer qu'une partie : on ne retire du tampon que ce qui est vraiment parti
// le reste part au prochain tour

void Server::handleWrite(int fd)
{
	std::string const& msg = clients_[fd]->getExitBuffer();
	ssize_t nbytes = send(fd, msg.c_str(), msg.size(), 0);
	if(nbytes == -1)
	{
		clients_[fd]->requestDisconnect("Write error");
		return;
	}
	clients_[fd]->removeSentBytes(nbytes);
}

// Seule porte d'entree pour un nouvel appelant. 
// On cree sa fiche, on la range dans l'annuaire(client_)
// et on ajoute son voyant au tableau(pollFds_)
void Server::addClient(int fd, std::string const& ipAddress)
{
	Client* newClient = new Client(fd, ipAddress);
	clients_[fd] = newClient;
	struct pollfd newPfd;
	newPfd.fd = fd;
	newPfd.events = POLLIN;
	newPfd.revents = 0;
	pollFds_.push_back(newPfd);
}

// Seule porte de sortie d'un appelant. 
// On raccroche et on dechire sa fiche, puis on retire de l'annuaire et du tableau de voyants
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

// Depart propre d'un appelant, dans un ordre : 
// prevenir les salons, le retirer et dechirer sa fiche
// Dans l'autre sens, les salons garderaient un lien vers une fiche detruite
void Server::disconnectClient(int fd)
{
	broadcastQuit(clients_[fd]);
	removeFromAllChannels(clients_[fd]);
	removeClient(fd);
}

// Annonce le depart a tous ceux qui partagent au moins un salon avec lui
// Le set evite qu'une meme personne recoive l'annonce en doublon
void Server::broadcastQuit(Client* client)
{
	std::string message = ':' + client->getPrefix() + " QUIT :" + client->getExitMessage();
	std::set<Client*> recipients;
	for(std::set<std::string>::const_iterator t = client->getJoinedChannels().begin(); t != client->getJoinedChannels().end(); ++t)
	{
		Channel* addr = getChannel(*t);
		if(addr)
			recipients.insert(addr->getMembers().begin(), addr->getMembers().end());
	}
	// celui qui part a pas besoin de son annonce
	recipients.erase(client);
	for(std::set<Client*>::iterator it = recipients.begin(); it != recipients.end(); ++it)
		(*it)->enqueue(message);
}

// Retire l'appelant de tous ses salons> Un salon qui devient vide est supprime
void Server::removeFromAllChannels(Client* client)
{
	for(std::set<std::string>::const_iterator t = client->getJoinedChannels().begin(); t != client->getJoinedChannels().end(); ++t)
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

// Rend le mdp compare par PASS
std::string const& Server::getPassword() const
{
	return password_;
}

// Rend la date de mise en service, envoye au client a son arrivee
std::string const& Server::getCreationTime() const
{
	return serverTime_;
}

// Cherche un appelant par son pseudo
Client* Server::getClientByNick(std::string const& name)
{
	for(std::map<int, Client*>::iterator t = clients_.begin(); t != clients_.end(); ++t)
		if(ircToLower(t->second->getNick()) == ircToLower(name))
			return t->second;
	return NULL;
}

// Cherche un salon avec son nom
Channel* Server::getChannel(std::string const& name)
{
	std::map<std::string, Channel*>::iterator t = channels_.find(ircToLower(name)) ;
	if(t != channels_.end())
		return t->second;
	return NULL;
}

// Rend les salons existants (utilise par LIST)
std::map<std::string, Channel*> const& Server::getAllChannels() const
{
	return channels_;
}

// Cree un salon, ou rend celui qui existe deja sous le meme nom
Channel* Server::createChannel(std::string const& name)
{
	Channel* addr = getChannel(name);
	if(addr)
		return addr;
	Channel* newChannel = new Channel(name);
	channels_[ircToLower(name)] = newChannel;
	return newChannel;
}

// SUpprime un salon : on le libere et on le retire de l'annuaire
void Server::removeChannel(std::string const& name)
{
	std::map<std::string, Channel*>::iterator t = channels_.find(ircToLower(name)) ;
	if(t != channels_.end())
	{
		delete(t->second);
		channels_.erase(t);
	}
}