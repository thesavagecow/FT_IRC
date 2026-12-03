#pragma once
#include <string>
#include <ctime>
#include <set>

/// @brief Un client connecte au serveur, avec son identite, ses messages en attente et son etat
class Client
{
	private:
		//identite
		int fd_; // numero de la co
		std::string address_; // adresse ip du client
		std::string nickname_; // pseudo
		std::string userName_; // nom d'utilisateur
		std::string realName_; // nom reel

		//tampons
		std::string entryBuffer_; // recu mais pas encore traite
		std::string exitBuffer_; // a envoyer au client

		//inscription
		bool passwordValidated_; // bon mdp recu 
		bool nicknameValidated_; // pseudo recu
		bool userValidated_; // USER recu 
		bool isRegistered_; // inscription terminee

		//depart
		bool toDisconnect_; // a deco en fin de tour
		bool lastChance_; // derniere chance deja donnee pour finir d'envoyer
		std::string exitMessage_; // raison du depart

		//activite
		time_t lastActivity_; // heure du dernier message recu 
		bool pingPending_; // ping envoye, reponse attendue

		//salons
		std::set<std::string> channels_; // nom des salons rejoints
	public:
		Client(int fd, std::string const& address);
		~Client();

		// ---- Identite ----
		
		/// @brief rend le numero de la connexion
		int getFD() const;
		
		/// @brief Lit ou change le pseudo
		std::string const& getNick() const;
		void setNick(std::string const& nickname);

		/// @brief Lit ou change le nom d'utilisateur
		std::string const& getUser() const;
		void setUser(std::string const& username);

		/// @brief Lit ou change le nom reel
		std::string const& getRealName() const;
		void setRealName(std::string const& realname);

		/// @brief Rend l'adresse IP du client
		std::string const& getAddress() const;

		/// @brief Construit l'identite complete du client : pseudo!utilisateur@adresse
		std::string getPrefix() const;

		// ---- Inscription ----
	
		/// @brief Indique et note que le mdp est bon et bien recu
		bool hasPass() const;
		void setPass(bool passwordValidated);
		
		/// @brief Indique et note que l'inscription est good
		bool isRegistered() const;
		void setRegistered(bool registered);
		
		/// @brief Ok si mdp, pseudo et nom d'utilisateur recus
		bool canRegister() const;
		
		// ---- Tampon d'entree ----

		/// @brief Ajoute ce qui vient d'etre recu a la fin du tampon d'entree
		/// @param str les octets recus
		/// @param octets leur nombre
		void addToEntryBuffer(char const* str, size_t octets);

		/// @brief Sort une ligne complete du tampon d'entree, s'il y a
		/// @param lineEntryBuffer recoit la ligne, sans son retour a la ligne 
		/// @return vrai si ligne trouvee
		bool extractLine(std::string& lineEntryBuffer);

		/// @brief Rend la taille du tampon d'entree
		size_t getEntryBufferSize() const;

		// ---- Tampon de sortie ----

		/// @brief Ajoute une ligne a envoyer au client + retour a la ligne
		void enqueue(std::string const& line);

		/// @brief Rend tout ce qui doit etre envoye
		std::string const& getExitBuffer() const;
		
		/// @brief Retire du debut du tampon ce qui vient d'etre vraiment envoye
		/// @param octets le nombre d'octet envoye
		void removeSentBytes(size_t octets);
		
		/// @brief Vrai s'il reste quelque chose a envoyer au client
		bool hasDataToSend() const;
		
		// ---- Depart ----
		
		/// @brief Marque le client pour qu'il soit deco a la fin du tour 
		/// et si deja marque, la premiere raison est gardee
		/// @param reason la raison du depart, montree aux autres clients 
		void requestDisconnect(std::string const& reason);

		/// @brief Vrai si le client doit etre deco
		bool isToDisconnect() const;
		
		/// @brief Rend la raison du depart
		std::string const& getExitMessage() const; 

		/// @brief Indique et note que la derniere chance a ete donnee 
		/// pour envoyer ses messages avant la deco 
		bool hasLastChance() const;
		void setLastChance(bool lastChance);
		
		// ---- Activite ----

		/// @brief Lit ou change l'heure du dernier message recu
		time_t getLastActivity() const;
		void setLastActivity(time_t lastActivity);

		/// @brief Indique et note qu'un PING a ete envoye et qu'on attend une reponse
		bool isPingPending() const;
		void setPingPending(bool pingPending);
		
		// ---- Salons ----

		/// @brief Rend les noms des salons rejoints par le client
		std::set<std::string> const& getJoinedChannels() const;

		/// @brief Ajoute ou retire un salon de la liste du client
		void joinChannel(std::string const& channelName);
		void leaveChannel(std::string const& channelName);
};