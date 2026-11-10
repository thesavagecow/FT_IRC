#include "Server.hpp"
#include <stdexcept>
#include <iostream>
#include <sstream>
#include <limits>
#include <csignal>

//Point d'entree du standard: on verif les reglages donnes au lancement. On prepare les reactions aux signaux
//on met le standard en service.

//Interrupteur general. Vaut 0 tant que le standard doit tourner et passe a 1 quand on demande l'arret (ctrl+c)
volatile std::sig_atomic_t g_signal_status = 0;

//Verifie le numero du post demande au lancement. Rend le numero pret a l'emploi ou leve exception si invalide.
int parsePort(std::string strPort)
{
	
	if(strPort.empty())
		throw std::runtime_error("Error: string empty.\n");
	for(size_t i = 0; i < strPort.size(); i++)
	{
		if(!isdigit(static_cast<unsigned char>(strPort[i])))
			throw std::runtime_error("Error: the format expected is composed by only numbers.\n");
	}
	int valuePort = 0;
	std::stringstream ss(strPort);
	ss >> valuePort;
	if(valuePort < 1024 || valuePort > 65535)
		throw std::runtime_error("Error: the port must be have included between 1024 and 65535.\n");
	return valuePort;
}

//Reaction au ctrl+c. On bascule juste l'interrupteur general. 
//Le standard le verra au prochain tour et s'arretera de lui-meme, en raccrochant les lignes proprement.
void sigintSignal(int sig)
{
	(void) sig;
	g_signal_status = 1;
}

int main(int ac, char **av)
{
	try
	{
		if(ac != 3)
			throw std::runtime_error("Error: the number of arguments is incorrect.\n The format expected is : ./ircserv <port> <password>\n");
		int port = parsePort(av[1]);
		std::string strPassword = av[2];
		if(strPassword.empty())
			throw std::runtime_error("Error: password required.\n");
		Server standard(port, strPassword);
		//ctrl+c bascule l'interrupteur au lieu de couper cash. SIGPIPE est ignore pour ne pas tout faire
		//tomber quand on parle a quelqu'un qui vient de raccrocher.
		std::signal(SIGINT, sigintSignal);
		std::signal(SIGPIPE, SIG_IGN);
		standard.connectSocket();
		standard.pollLoop();
	}
	catch(const std::exception& e)
	{
		std::cerr << e.what() << '\n';
		return 1;
	}
	return 0;
}