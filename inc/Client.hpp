#pragma once
#include <string>
#include <ctime>
#include <set>

class Client
{
	private:
		std::set<std::string> channels_;
		int fd_;
		std::string entryBuffer_;
		std::string exitBuffer_;
		std::string nickname_;
		std::string userName_;
		std::string realName_;
		std::string address_;
		bool passwordValidated_;
		bool nicknameValidated_;
		bool userValidated_;
		bool isRegistered_;
		bool toDisconnect_;
		bool note_;
		std::string exitMessage_;
		time_t lastActivity_;

	public:
		Client(int fd, std::string address);
		int getFD() const;

		void setLastActivity(time_t lastActivity);
		size_t getEntryBufferSize() const;
		//lire et ecrire le pseudo
		std::string const& getNick() const;
		void setNick(std::string const& nickname);
		
		//lire et ecrire le nom d'utilisateur
		std::string const& getUser() const;
		void setUser(std::string const& username);

		//lire et ecrire le nom reel
		std::string const& getRealName() const;
		void setRealName(std::string const& realname);

		//lire l'adresse
		std::string const& getAddress() const;

		//construire l'identite pseudo!user@adresse 
		std::string getPrefix() const;

		//suivi du mdp
		bool hasPass() const;
		void setPass(bool passwordValidated);
		
		//suivi de l'inscription
		bool isRegistered() const;
		void setRegistered(bool registered);

		bool hasNote() const;
		void setNote(bool note);

		//Verification que mdp, pseudo et user sont valides.
		bool canRegister() const;

		//Ajoute les octets valides au moment de la lecture dans recv au buffer d'entree
		void addToEntryBuffer(char const* str, size_t octets);

		//Extraire une ligne complete du tampon s'il y en a une
		bool extractLine(std::string& lineEntryBuffer);

		//Ajoute une line au tampon de sortie + \r\n
		void enqueue(std::string const& line);
		
		//Lecture dans exit pour renvoyer le texte a send
		std::string const& getExitBuffer() const;

		//Retire du debut d'exit le nombre d'octets partis dans send
		void removeSentBytes(size_t octets);

		//Decider si on active POLLOUT
		bool hasDataToSend() const;

		//Passe toDisconnect a vrai et range la raison dans exitMessage_
		void requestDisconnect(std::string reason);

		//Lecture du message de sortie
		std::string getExitMessage() const; 

		//En fin de tour de boucle pour avoir la valeur de toDisconnect_
		bool isToDisconnect() const;

		std::set<std::string> const& getChannels() const;
		void joinChannel(std::string const& channelName);
		void leaveChannel(std::string const& channelName);

		~Client();
};