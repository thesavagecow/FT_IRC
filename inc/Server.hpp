#pragma once
#include <vector>
#include <map>
#include <poll.h>
#include <csignal>
#include <iostream>
#include "Client.hpp"

extern volatile std::sig_atomic_t g_signal_status;

class Server
{
	private:
		std::vector<pollfd> pollFds_;
		std::map<int, Client*> clients_;
		int openFD_;
		int port_;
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
	public:
		Server(int port, std::string password) : openFD_(-1), port_(port), password_(password) {}
		void connectSocket();
		void pollLoop();
		~Server();
};