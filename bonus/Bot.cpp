#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <poll.h>
#include <unistd.h>
#include <cstring>
#include <cstdlib>
#include <iostream>
#include <string>

/* envoie une ligne au server en ajoutant /r/n */
static void sendLine(int fd, const std::string &line) {
	std::string msg = line + "\r\n";
	send(fd, msg.c_str(), msg.size(), 0);
}

/* recup le pseudo ds le prefixe */
static std::string getNick(const std::string &line) {
	return (line.substr(1, line.find('!') - 1));
}

/* reagit a une ligne recue du serveur */
static void handleLine(int fd, const std::string& line, const std::string &channel) {
	std::cout << line << std::endl;
	if (line.find(" PING ") != std::string::npos)
		sendLine(fd, "PONG :ircserv");
	else if (line.find(" 001 ") != std::string::npos)
		sendLine(fd, "JOIN " + channel);
	else if (line.find( " PRIVMSG " + channel + " :!hello") != std::string::npos)
		sendLine(fd, "PRIVMSG " + channel + " :Hello " + getNick(line) + " !");
}

int main(int argc, char **argv) {
	if (argc != 4) {
		std::cerr << "Usage: ./ircbot <port> <password> <#channel>" << std::endl;
		return 1;
	}
	int fd = socket(AF_INET, SOCK_STREAM, 0);
	struct sockaddr_in addr;
	std::memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_port = htons(std::atoi(argv[1]));
	addr.sin_addr.s_addr = inet_addr("127.0.0.1");
	if (fd < 0 || connect(fd, (struct sockaddr *)& addr, sizeof(addr)) < 0) {
		std::cerr << "Error: cannot connect to the server" << std::endl;
		return (1);
	}

	sendLine(fd, "PASS " + std::string(argv[2]));
	sendLine(fd, "NICK Bot");
	sendLine(fd, "USER bot 0 * :bot");

	std::string buffer;
	char buf[512];
	struct pollfd pfd;
	pfd.fd = fd;
	pfd.events = POLLIN;
	while (poll(&pfd, 1, -1) > 0) {
		ssize_t bytes = recv(fd, buf, sizeof(buf), 0);
		if (bytes <= 0)
			break;
		buffer.append(buf, bytes);
		size_t pos;
		while ((pos = buffer.find("\r\n")) != std::string::npos) {
			handleLine(fd, buffer.substr(0, pos), argv[3]);
			buffer.erase(0, pos + 2);
		}
	}
	close(fd);
	return 0;
}