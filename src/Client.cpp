#include "Client.hpp"

Client::Client(int fd, std::string const& address) : fd_(fd), address_(address) 
{
	passwordValidated_ = false;
	nicknameValidated_ = false;
	userValidated_ = false;
	isRegistered_ = false;
	toDisconnect_ = false;
	lastChance_ = false;
	pingPending_ = false;
	lastActivity_ = time(NULL);
}

Client::~Client() {}

int Client::getFD() const 
{
	return fd_;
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
	return nickname_+'!'+userName_+'@'+address_;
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

bool Client::canRegister() const 
{
	return passwordValidated_ && nicknameValidated_ && userValidated_;
}

void Client::addToEntryBuffer(char const* str, size_t octets) 
{
	entryBuffer_.append(str, octets);
}

bool Client::extractLine(std::string& lineEntryBuffer) 
{
	// un ligne est complete qu'avec son /n, si absent on attend
	std::string::size_type pos = entryBuffer_.find('\n');
	if(pos == std::string::npos)
		return false;
	lineEntryBuffer = entryBuffer_.substr(0, pos);
	// IRC termine les lignes par \r\n mais nc envoie que \n :
	// on accepte les deux et on retire le \r s'il est la
	if(!lineEntryBuffer.empty() && lineEntryBuffer[pos - 1] == '\r') 
		lineEntryBuffer.erase(pos - 1, 1);		
	entryBuffer_.erase(0, pos + 1); // on retire la ligne lue et son \n
	return true;
}

size_t Client::getEntryBufferSize() const
{
	return entryBuffer_.size();
}

void Client::enqueue(std::string const& line) 
{
	// \r\n est ajoute ici et aucune commande ne peut l'oublier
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
	return !exitBuffer_.empty();
}

void Client::requestDisconnect(std::string const& reason) 
{
	if(toDisconnect_)
		return;
	toDisconnect_ = true;
	exitMessage_ = reason;
}

bool Client::isToDisconnect() const 
{
	return toDisconnect_;
}

std::string const& Client::getExitMessage() const 
{
	return exitMessage_;
}

bool Client::hasLastChance() const
{
	return lastChance_;
}

void Client::setLastChance(bool lastChance)
{
	lastChance_ = lastChance;
}

time_t Client::getLastActivity() const
{
	return lastActivity_;
}

void Client::setLastActivity(time_t lastActivity)
{
	lastActivity_ = lastActivity;
}

bool Client::isPingPending() const
{
	return pingPending_;
}

void Client::setPingPending(bool pingPending)
{
	pingPending_ = pingPending;
}

std::set<std::string> const& Client::getJoinedChannels() const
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