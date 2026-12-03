#include "Server.hpp"
#include <stdexcept>
#include <iostream>
#include <sstream>
#include <cctype>
#include <csignal>

// Point d'entree du standard: on verif les reglages donnes au lancement. 
// On prepare les reactions aux signaux et on met le standard en service.

// Interrupteur general. Vaut 0 tant que le standard doit tourner et passe a 1 
// quand on demande l'arret (Ctrl+C)
volatile std::sig_atomic_t g_signal_status = 0;

// Verifie le numero du poste demande au lancement. 
// Rend le numero pret a l'emploi ou leve exception si invalide.
static int parsePort(std::string const& strPort)
{
	if(strPort.empty())
		throw std::runtime_error("Error: port is empty");
	// que des chiffres acceptes
	for(size_t i = 0; i < strPort.size(); i++)
	{
		if(!isdigit(static_cast<unsigned char>(strPort[i])))
			throw std::runtime_error("Error: port must contain only digits");
	}
	int valuePort = 0;
	std::stringstream ss(strPort);
	ss >> valuePort;
	// sous 1024, les ports sont reserves pour l'administrateur
	if(valuePort < 1024 || valuePort > 65535)
		throw std::runtime_error("Error: port must be between 1024 and 65535");
	return valuePort;
}

// Reaction au Ctrl+C: On bascule juste l'interrupteur general. 
// Le standard le verra au prochain tour et s'arretera de lui-meme, 
// en raccrochant les lignes proprement.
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
			throw std::runtime_error("Error: Usage: ./ircserv <port> <password>");
		int port = parsePort(av[1]);
		std::string strPassword = av[2];
		if(strPassword.empty())
			throw std::runtime_error("Error: password required");
		Server standard(port, strPassword);
		// Ctrl+C bascule l'interrupteur au lieu de couper cash. 
		// SIGPIPE est ignore pour ne pas tout faire
		// tomber quand on parle a quelqu'un qui vient de raccrocher.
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