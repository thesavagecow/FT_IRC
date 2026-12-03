#include "Parser.hpp"
#include <cctype>

Message parseMessage(std::string const& rawLine)
{
	std::string tmp = rawLine;
	Message msg;

	// 1. Prefix : si la ligne commence par ":", tout jusqu'au premier espace
	if(!rawLine.empty() && rawLine[0] == ':')
	{
		size_t pos = tmp.find(' ');
		if(pos == std::string::npos)
			return msg;
		msg.prefix = tmp.substr(1, pos - 1); // sans le ":"
		tmp.erase(0, pos + 1); // on retire le prefixe et son espace
	}

	// 2. Commande : le premier mot, mis en maj
	size_t start = tmp.find_first_not_of(' '); // on saute les espaces en trop
	if(start == std::string::npos)
		return msg;
	size_t end = tmp.find_first_of(' ', start);
	msg.command = tmp.substr(start, end - start);
	msg.command = toUpper(msg.command);
	tmp.erase(0, end);

	// 3. Params : un mot a la fois
	while(!tmp.empty())
	{
		start = tmp.find_first_not_of(' ');
		if(start == std::string::npos)
			return msg;

		// 4. Un mot qui commence par ":" : tout le reste de la ligne jusqu'a la fin
		if(tmp[start] == ':')
		{
			std::string rest = tmp.substr(start + 1); // sans le ":"
			msg.params.push_back(rest);
			return msg;
		}
		end = tmp.find_first_of(' ', start);
		std::string partLine = tmp.substr(start, end - start);
		msg.params.push_back(partLine);
		tmp.erase(0, end); // on retire le mot lu
	}
	return msg;
}

std::string toUpper(std::string const& nameCmd)
{
	std::string result = nameCmd;
    for (size_t i = 0; i < result.size(); i++)
        result[i] = std::toupper(static_cast<unsigned char>(result[i])); // cast car la fonction refuse les chars negatifs
    return result;
}
