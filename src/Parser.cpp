#include "Parser.hpp"
#include <cctype>

Message parseMessage(const std::string &rawLine)
{
	std::string tmp = rawLine;
	Message msg;
	if(!rawLine.empty() && rawLine[0] == ':')
	{
		size_t pos = tmp.find(' ');
		if(pos == std::string::npos)
			return msg;
		msg.prefix = tmp.substr(1, pos - 1);
		tmp.erase(0, pos + 1);
	}
	size_t start = tmp.find_first_not_of(' ');
	if(start == std::string::npos)
		return msg;
	size_t end = tmp.find_first_of(' ', start);
	msg.command = tmp.substr(start, end - start);
	msg.command = toUpper(msg.command);
	tmp.erase(0, end);
	while(!tmp.empty())
	{
		start = tmp.find_first_not_of(' ');
		if(start == std::string::npos)
			return msg;
		if(tmp[start] == ':')
		{
			std::string rest = tmp.substr(start + 1);
			msg.params.push_back(rest);
			return msg;
		}
		end = tmp.find_first_of(' ', start);
		std::string partLine = tmp.substr(start, end - start);
		msg.params.push_back(partLine);
		tmp.erase(0, end);
	}
	return msg;
}

std::string toUpper(const std::string &nameCmd)
{
	std::string result = nameCmd;
    for (size_t i = 0; i < result.size(); i++)
        result[i] = std::toupper(static_cast<unsigned char>(result[i]));
    return result;
}
