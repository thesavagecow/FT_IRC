#include "Client.hpp"

Client::Client(int fd, std::string address) : fd_(fd), address_(address) 
{
	passwordValidated_ = false;
	nicknameValidated_ = false;
	userValidated_ = false;
	isRegistered_ = false;
	toDisconnect_ = false;
	note_ = false;
	lastActivity_ = 0;
}

int Client::getFD() const 
{
	return fd_;
}

size_t Client::getEntryBufferSize() const
{
	return entryBuffer_.size();
}

void Client::setLastActivity(time_t lastActivity)
{
	lastActivity_ = lastActivity;
}

std::string const& Client::getNick() const 
{
	return nickname_;
}

void Client::setNick(std::string const& nickname) 
{
	nickname_ = nickname;
	nicknameValidated_ = true;
}

std::string const& Client::getUser() const 
{
	return userName_;
}

void Client::setUser(std::string const& username) 
{
	userName_ = username;
	userValidated_ = true;
}

std::string const& Client::getRealName() const 
{
	return realName_;
}

void Client::setRealName(std::string const& realname) 
{
	realName_ = realname;
}

std::string const& Client::getAddress() const 
{
	return address_;
}

std::string Client::getPrefix() const 
{
	return (nickname_+'!'+userName_+'@'+address_);
}

bool Client::hasPass() const 
{
	return passwordValidated_;
}

void Client::setPass(bool passwordValidated) 
{
	passwordValidated_ = passwordValidated;
}

bool Client::isRegistered() const 
{
	return isRegistered_;
}

void Client::setRegistered(bool registered) 
{
	isRegistered_ = registered;
}

bool Client::hasNote() const
{
	return note_;
}

void Client::setNote(bool note)
{
	note_ = note;
}


bool Client::canRegister() const 
{
	if(passwordValidated_ == true && nicknameValidated_ == true && userValidated_ == true)
		return true;
	return false;
}

void Client::addToEntryBuffer(char const* str, size_t octets) 
{
	entryBuffer_.append(str, octets);
}

bool Client::extractLine(std::string& lineEntryBuffer) 
{
	std::string::size_type pos = entryBuffer_.find('\n');
	if(pos == std::string::npos)
		return false;
	else
	{
		lineEntryBuffer = entryBuffer_.substr(0, pos);
		if(!lineEntryBuffer.empty() && lineEntryBuffer[pos - 1] == '\r') 
			lineEntryBuffer.erase(pos - 1, 1);		
		entryBuffer_.erase(0, pos + 1);
	}
	return true;
}

void Client::enqueue(std::string const& line) 
{
	exitBuffer_ += line + "\r\n";
}

std::string const& Client::getExitBuffer() const 
{
	return exitBuffer_;
}

void Client::removeSentBytes(size_t octets) 
{
	exitBuffer_.erase(0, octets);
}

bool Client::hasDataToSend() const 
{
	if(!exitBuffer_.empty())
		return true;
	return false;	
}

void Client::requestDisconnect(std::string reason) 
{
	if(toDisconnect_ == true)
		return;
	toDisconnect_ = true;
	exitMessage_ = reason;
}

std::string Client::getExitMessage() const 
{
	return exitMessage_;
}

bool Client::isToDisconnect() const 
{
	if(toDisconnect_ == true)
		return true;
	return false;
}

std::set<std::string> const& Client::getChannels() const
{
	return channels_;
}

void Client::joinChannel(std::string const& channelName)
{
	channels_.insert(channelName);
}

void Client::leaveChannel(std::string const& channelName)
{
	channels_.erase(channelName);
}

Client::~Client() {}
