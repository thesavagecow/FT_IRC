#pragma once
#include "Client.hpp"
#include "Channel.hpp"
#include <vector>
#include <map>
#include <poll.h>
#include <csignal>
#include <string>

/// @brief Vrai quand on fait Ctrl+C: la boucle s'arrete
extern volatile std::sig_atomic_t g_signal_status;

/// @brief Le serveur IRC
class Server
{
	private:
		//config
		int openFD_; // numero de la connexion d'ecoute
		int port_; // port d'ecoute
		std::string password_; // mdp du serveur
		std::string serverTime_; // date de creation du serveur

		//annuaires
		std::vector<pollfd> pollFds_; // connexions surveillees par poll
		std::map<int, Client*> clients_; // clients, ranges par numero de connexion
		std::map<std::string, Channel*> channels_; // salons, ranges par nom en minuscule

		//copie
		Server(Server const& other); 
		Server& operator=(Server const& other);

		// ---- Ecoute ----

		/// @brief Ferme la co d'ecoute
		void closeListenFd();
		
		/// @brief Accepte un nouveau client qui se co
		void acceptNewClient();   

		// ---- Boucle ----
		
		/// @brief Prepare ce que poll doit surveiller a chaque connexion
		void buildPollArray(); 

		/// @brief Traite ce qui s'est passe sur une connexion (arrivee, lecture, ecriture, coupure)
		/// @param index la pos de la connexion dans pollFds_
		void handleEvent(size_t index); 

		/// @brief Deconnecte en fin de tour les clients marques pour partir
		void cleanDisconnected(); 

		// ---- Lecture/Ecriture ----

		/// @brief Lit ce qu'un client vient d'envoyer
		/// @param fd le numero de sa connexion
		void handleRead(int fd); 

		/// @brief Traite chaque ligne complete recue d'un client
		void processInbuf(Client* client); 

		/// @brief Envoie a un client ce qui l'attend
		void handleWrite(int fd); 
		
		// ---- Clients ----

		/// @brief Enregistre un nouveau client
		void addClient(int fd, std::string const& ipAddress); 

		/// @brief Ferme la connexion d'un client et le supprime
		void removeClient(int fd); 

		/// @brief Fait partir un client proprement en prevenant ses salons
		void disconnectClient(int fd); 

		/// @brief Annonce le depart d'un client a tous ceux qui sont dans le meme salon
		void broadcastQuit(Client* client);

		/// @brief Retire un client de tous ses salons et supprime les salons vides
		void removeFromAllChannels(Client* client); 
		
	public:
		Server(int port, std::string const& password);
		~Server();

		// ---- Lancement ----

		/// @brief Ouvre la connexion d'ecoute sur le port
		void connectSocket();

		/// @brief Boucle principale: attend et traite les events jusqu'au Ctrl+C
		void pollLoop();
		
		// ---- Informations sur le serveur ----

		/// @brief Rend le mdp du serveur
		std::string const& getPassword() const;

		/// @brief Rend la date de creation du serveur 
		std::string const& getCreationTime() const;
		
		// ---- Annuaire des clients ----

		/// @brief Cherche un client par son pseudo
		/// @return Le client ou NULL s'il n'existe pas
		Client* getClientByNick(std::string const& name);
		
		// ---- Annuaire des salons ----

		/// @brief Cherche un salon par son nom
		/// @return Le salon ou NULL
		Channel* getChannel(std::string const& name);

		/// @brief Rend tous les salons existants
		std::map<std::string, Channel*> const& getAllChannels() const;
		
		/// @brief Cree un salon ou rend celui qui existe deja avec ce nom
		Channel* createChannel(std::string const& name);
		
		/// @brief Supprime un salon
		void removeChannel(std::string const& name);
};