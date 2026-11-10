#pragma once
#include <iostream>
#include <vector>

struct Message
{
	std::string prefix;
	std::string command;
	std::vector<std::string> params;
};

Message parseMessage(const std::string &rawLine);
std::string toUpper(const std::string &nameCmd);