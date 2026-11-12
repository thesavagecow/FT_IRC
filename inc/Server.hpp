#pragma once
#include <vector>
#include <map>
#include <poll.h>
#include <csignal>
#include <iostream>
#include "Client.hpp"
#include "Channel.hpp"

extern volatile std::sig_atomic_t g_signal_status;

class Server
{
	private:
		std::vector<pollfd> pollFds_;
		std::map<int, Client*> clients_;
		std::map<std::string, Channel*> channels_;
		int openFD_;
		int port_;
		std::string serverTime_;
		std::string password_;
		Server(Server const& other);
		Server& operator=(Server const& other);
		void closeListenFd();
		void acceptNewClient();
		void addClient(int fd, std::string const& ipAddress);
		void removeClient(int fd);
		void cleanDisconnected();
		void buildPollArray();
		void handleEvent(size_t index);
		void handleRead(int fd);
		void processInbuf(Client* client);
		void handleWrite(int fd);
		void disconnectClient(int fd);
		void broadcastQuit(Client* client);
		void removeFromAllChannels(Client* client);
		
		public:
		Server(int port, std::string password);
		void connectSocket();
		void pollLoop();
		std::string const& getPassword() const;
		std::string const& getTime() const;
		Channel* getChannel(const std::string& name);
		const std::map<std::string, Channel *> &getChannels() const;
		Client* getClientByNick(const std::string& name);
		Channel* createChannel(const std::string& name);
		void removeChannel(const std::string& name);
		~Server();
};