#pragma once
#include <string>
#include <vector>

/// @brief Une ligne IRC decoupee pour etre traitee par le repartiteur 
/// Exemple : ":alice PRIVMSG #a :salut"
/// prefix = "alice"
/// command = "PRIVMSG"
/// params = ["#a",  "salut"]
struct Message
{
	std::string prefix; //qui parle, sans le ":"
	std::string command; //toujours en maj
	std::vector<std::string> params; //le dernier param apres ":"
};

/// @brief Decoupe une ligne brute en prefixe, commande et param
/// @param rawLine la ligne recue sans son \r\n
/// @return le message rempli
Message parseMessage(std::string const& rawLine);

/// @brief Met le texte en maj pour normaliser le nom de la commande
/// @param nameCmd le texte a convertir
/// @return une copie du texte en maj
std::string toUpper(std::string const& nameCmd);