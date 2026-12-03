#include "CommandsB.hpp"
#include "Client.hpp"
#include "Replies.hpp"
#include <map> // création d'un map pour lier le nom de la command exemple "JOIN" à la fonction correspondante par exemple "cmdJoin"
#include "Server.hpp"
#include "Channel.hpp"
#include "Utils.hpp"

static const size_t MAX_SIZE_LINE = 510; // une constante pour la longueur d'un message 510 char + \r\n

static std::string truncateMsg(std::string msg) {
    if (msg.size() > MAX_SIZE_LINE)
        msg.resize(MAX_SIZE_LINE);
    return msg;
}

static void sendNames(Client &client, Channel *channel) {
    client.enqueue(RPL_NAMREPLY(client.getNick(), channel->getName(), channel->getNamesList()));
    client.enqueue(RPL_ENDOFNAMES(client.getNick(), channel->getName()));
}

static void sendTopic(Client &client, Channel *channel)  {
    if (channel->hasTopic())
        client.enqueue(RPL_TOPIC(client.getNick(), channel->getName(), channel->getTopic()));
    else
        client.enqueue(RPL_NOTOPIC(client.getNick(), channel->getName()));
}

static void partChannel(Server &server, Client &client, Channel *channel, const std::string &reason) {
        std::string message = channel->getName();
        if (!reason.empty()) {
            message += " :" + reason;
        }
        channel->broadcast(userMessage(client.getPrefix(), "PART", message), NULL);
        channel->removeMember(&client);
        client.leaveChannel(channel->getName());
        if (channel->isEmpty())
            server.removeChannel(channel->getName());
}

void cmdJoin(Server &server, Client &client, Message const &msg) {
    if (msg.params.empty() || msg.params[0].empty())
    {
        client.enqueue(ERR_NEEDMOREPARAMS(client.getNick(), "JOIN"));
        return ;
    }
    if (msg.params[0] == "0") // pour join 0 cad quitter tous les canaux d'un coup
    {
        std::set<std::string> channels = client.getJoinedChannels();
        for (std::set<std::string>::const_iterator it = channels.begin(); it != channels.end(); it++) {
            Channel *channel = server.getChannel(*it);
            if (channel)
                partChannel(server, client, channel, "");
        }
        return ;
    }
    std::vector<std::string> names = split(msg.params[0], ',');
    std::vector<std::string> keys;
    if (msg.params.size() >= 2)
        keys = split(msg.params[1], ',');
    for (size_t i = 0; i < names.size(); i++)
    {
        if (names[i].empty())
            continue;
        std::string key;
        if (i < keys.size())
            key = keys[i];
        if (!isValidChannelName(names[i]))
        {
            client.enqueue(ERR_NOSUCHCHANNEL(client.getNick(), names[i]));
            continue;
        }
        Channel *channel = server.getChannel(names[i]);
        bool isNew = true;
        if (channel && channel->isMember(&client))
            continue;
        if (channel) // vérification des modes du channel
        {
            isNew = false;
            if (channel->hasKey() && channel->getKey() != key)
            {
                client.enqueue(ERR_BADCHANNELKEY(client.getNick(), names[i]));
                continue;
            }
            if (channel->isInviteOnly() && !channel->isInvited(client.getNick()))
            {
                client.enqueue(ERR_INVITEONLYCHAN(client.getNick(), names[i]));
                continue;
            }
            if (channel->hasLimit() && channel->getMemberCount() >= static_cast<size_t>(channel->getLimit())) {
                client.enqueue(ERR_CHANNELISFULL(client.getNick(), names[i]));
                continue;
            }
        }
        if (isNew) {
            channel = server.createChannel(names[i]);
            channel->addMember(&client);
            channel->addOperator(&client);
        }
        else
            channel->addMember(&client);
        client.joinChannel(channel->getName());
        channel->removeInvite(client.getNick());
        channel->broadcast(userMessage(client.getPrefix(), "JOIN", channel->getName()), NULL);
        sendTopic(client, channel);
        sendNames(client, channel);
    }
}

// Le client quitte un ou +sieurs canaux 
void cmdPart(Server &server, Client &client, Message const &msg) {
    if (msg.params.empty() || msg.params[0].empty())
    {
        client.enqueue(ERR_NEEDMOREPARAMS(client.getNick(), "PART"));
        return ;
    }
    std::vector<std::string> names = split(msg.params[0], ',');
    std::string reason;
    if (msg.params.size() >= 2)
        reason = msg.params[1];
    for (size_t i = 0; i < names.size(); i++) {
        if (names[i].empty())
            continue;
        Channel *channel = server.getChannel(names[i]);
        if (!channel) {
            client.enqueue(ERR_NOSUCHCHANNEL(client.getNick(), names[i]));
            continue;
        }
        if (!channel->isMember(&client)) {
            client.enqueue(ERR_NOTONCHANNEL(client.getNick(), names[i]));
            continue;
        }   
        partChannel(server, client, channel, reason);
    }
}

static void sendMessage(Server &server, Client &client, const Message &msg, bool isNotice) {
    if (msg.params.empty() || msg.params[0].empty())
    {
        if (!isNotice)
            client.enqueue(ERR_NORECIPIENT(client.getNick(), msg.command));
        return ;
    }
    if (msg.params.size() < 2 || msg.params[1].empty())
    {
        if (!isNotice)
            client.enqueue(ERR_NOTEXTTOSEND(client.getNick()));
        return ;
    }
    std::vector<std::string> targets = split(msg.params[0], ',');
    std::string message = msg.params[1];
    for (size_t i = 0; i < targets.size(); i++) {
        if (targets[i].empty())
            continue;
        if (targets[i][0] == '#' || targets[i][0] == '&') {
            Channel *channel = server.getChannel(targets[i]);
            if (!channel) {
                if (!isNotice)
                    client.enqueue(ERR_NOSUCHCHANNEL(client.getNick(), targets[i]));
                continue;
            }
            if (!channel->isMember(&client)) {
                if (!isNotice)
                    client.enqueue(ERR_CANNOTSENDTOCHAN(client.getNick(), channel->getName()));
                continue;
            }
            channel->broadcast(truncateMsg(userMessage(client.getPrefix(), msg.command, channel->getName() + " :" + message)), &client); // le message envoyé au canal est truncate s'il dépasse 510 char
        }
        else {
            Client *target = server.getClientByNick(targets[i]);
            if (!target || !target->isRegistered())
            {
                if (!isNotice)
                    client.enqueue(ERR_NOSUCHNICK(client.getNick(), targets[i]));
                continue;
            }
            target->enqueue(truncateMsg(userMessage(client.getPrefix(), msg.command, target->getNick() + " :" + message))); // le message renvoyer à la target est truncate si il dépasse 510
        }
    }
}

void cmdPrivmsg(Server &server, Client &client, Message const &msg) {
    sendMessage(server, client, msg, false);
}

void cmdNotice(Server &server, Client &client, Message const &msg) {
    sendMessage(server, client, msg, true);
}

void cmdNames(Server &server, Client &client, Message const &msg) {
    if (msg.params.empty() || msg.params[0].empty()) {   
        client.enqueue(RPL_ENDOFNAMES(client.getNick(), "*"));
        return ;
    }
    std::vector<std::string> names = split(msg.params[0], ',');
    for (size_t i = 0; i < names.size(); i++) {
        if (names[i].empty())
            continue;
        Channel *channel = server.getChannel(names[i]);
        if (!channel) {
            client.enqueue(RPL_ENDOFNAMES(client.getNick(), names[i]));
            continue;
        }
        sendNames(client, channel);
    }
}

void cmdList(Server &server, Client &client, Message const &msg) {
    client.enqueue(RPL_LISTSTART(client.getNick()));
    if (msg.params.empty() || msg.params[0].empty()) {   
       const std::map<std::string, Channel *> &channels = server.getAllChannels();
       for (std::map<std::string, Channel *>::const_iterator it = channels.begin(); it != channels.end(); it++) {
        client.enqueue(RPL_LIST(client.getNick(), it->second->getName(), toString(it->second->getMemberCount()), it->second->getTopic()));
       }
    }
    else {
        std::vector<std::string> names = split(msg.params[0], ',');
        for (size_t i = 0; i < names.size(); i++) {
            if (names[i].empty())
                continue;
            Channel *channel = server.getChannel(names[i]);
            if (!channel)
                continue;
            client.enqueue(RPL_LIST(client.getNick(), channel->getName(), toString(channel->getMemberCount()), channel->getTopic()));
        }
    }
    client.enqueue(RPL_LISTEND(client.getNick()));
}

void cmdTopic(Server &server, Client &client, Message const &msg) {
    if (msg.params.empty() || msg.params[0].empty()) {   
        client.enqueue(ERR_NEEDMOREPARAMS(client.getNick(), "TOPIC"));
        return ;
    }
    Channel *channel = server.getChannel(msg.params[0]);
    if (!channel) {
        client.enqueue(ERR_NOSUCHCHANNEL(client.getNick(), msg.params[0]));
        return;
    }
    if (!channel->isMember(&client)) {
        client.enqueue(ERR_NOTONCHANNEL(client.getNick(), channel->getName()));
        return ;
    }
    if (msg.params.size() == 1) {
        sendTopic(client, channel);
        return;
    }
    if (channel->isTopicLocked() && !channel->isOperator(&client)) {
        client.enqueue(ERR_CHANOPRIVSNEEDED(client.getNick(), channel->getName()));
        return;
    }
    channel->setTopic(msg.params[1]);
    std::string message = channel->getName() + " :" + msg.params[1];
    channel->broadcast(userMessage(client.getPrefix(), "TOPIC", message), NULL);
}

void cmdKick(Server &server, Client &client, Message const &msg) {
    if (msg.params.size() < 2 || msg.params[0].empty() || msg.params[1].empty()) {   
        client.enqueue(ERR_NEEDMOREPARAMS(client.getNick(), "KICK"));
        return ;
    }
    Channel *channel = server.getChannel(msg.params[0]);
    if (!channel) {
        client.enqueue(ERR_NOSUCHCHANNEL(client.getNick(), msg.params[0]));
        return;
    }
    if (!channel->isMember(&client)) {
        client.enqueue(ERR_NOTONCHANNEL(client.getNick(), channel->getName()));
        return ;
    }
    if (!channel->isOperator(&client)) {
        client.enqueue(ERR_CHANOPRIVSNEEDED(client.getNick(), channel->getName()));
        return ;
    }
    std::vector<std::string> targets = split(msg.params[1], ',');
    std::string reason = client.getNick();
    if (msg.params.size() >= 3 && !msg.params[2].empty())
        reason = msg.params[2];
    for (size_t i = 0; i < targets.size(); i++) {
        if (targets[i].empty())
            continue;
        Client *target = server.getClientByNick(targets[i]);
        if (!target || !channel->isMember(target)) {
            client.enqueue(ERR_USERNOTINCHANNEL(client.getNick(), targets[i], channel->getName()));
            continue;
        }
        std::string message = channel->getName() + " " + target->getNick() + " :" + reason;
        channel->broadcast(userMessage(client.getPrefix(), "KICK", message), NULL);
        channel->removeMember(target);
        target->leaveChannel(channel->getName());
         if (channel->isEmpty()) {
            server.removeChannel(channel->getName());
            return;
         }
    }
}

void cmdInvite(Server &server, Client &client, Message const &msg) {
    if (msg.params.size() < 2 || msg.params[0].empty() || msg.params[1].empty()) {   
        client.enqueue(ERR_NEEDMOREPARAMS(client.getNick(), "INVITE"));
        return ;
    }
    Channel *channel = server.getChannel(msg.params[1]);
    Client *target = server.getClientByNick(msg.params[0]);
    if (!target || !target->isRegistered()) {
        client.enqueue(ERR_NOSUCHNICK(client.getNick(), msg.params[0]));
        return ;
    }
    if (!channel) {
        client.enqueue(ERR_NOSUCHCHANNEL(client.getNick(), msg.params[1]));
        return;
    }
    if (!channel->isMember(&client)) {
        client.enqueue(ERR_NOTONCHANNEL(client.getNick(), channel->getName()));
        return ;
    }
    if (channel->isInviteOnly() && !channel->isOperator(&client)) {
        client.enqueue(ERR_CHANOPRIVSNEEDED(client.getNick(), channel->getName()));
        return;
    }
    if (channel->isMember(target)) {
        client.enqueue(ERR_USERONCHANNEL(client.getNick(), target->getNick(), channel->getName()));
        return;
    }
    channel->invite(target->getNick());
    client.enqueue(RPL_INVITING(client.getNick(), target->getNick(), channel->getName()));
    target->enqueue(userMessage(client.getPrefix(), "INVITE", target->getNick() + " " + channel->getName()));
}

static void addMode(std::string &applied, char &lastSign, char sign, char mode) {
    if (sign != lastSign) {
        applied += sign;
        lastSign = sign;
    }
    applied += mode;
}

void cmdMode(Server &server, Client &client, Message const &msg) {
    if (msg.params.empty() || msg.params[0].empty()) {   
        client.enqueue(ERR_NEEDMOREPARAMS(client.getNick(), "MODE"));
        return ;
    }
    if (msg.params[0][0] != '#' && msg.params[0][0] != '&') // ce n'est pas un canal 
    {
       if (ircToLower(msg.params[0]) != ircToLower(client.getNick())) {
            client.enqueue(ERR_USERSDONTMATCH(client.getNick()));
            return ;
       }
       client.enqueue(RPL_UMODEIS(client.getNick(), "+"));
       return ;
    }
    Channel *channel = server.getChannel(msg.params[0]);
    if (!channel) {
        client.enqueue(ERR_NOSUCHCHANNEL(client.getNick(), msg.params[0]));
        return ;
    }
    if (msg.params.size() == 1) {
        std::string params; 
        if (channel->isMember(&client)) {
            params = channel->getModeParams();
        }
        else if (channel->hasLimit()) {
            params = toString(channel->getLimit());
        }
        client.enqueue(RPL_CHANNELMODEIS(client.getNick(), channel->getName(), channel->getModeString(), params));
        client.enqueue(RPL_CREATIONTIME(client.getNick(), channel->getName(), toString(channel->getCreationTime())));
        return ;
    }
    // il y'a un paramètre avec MODE
    if (!channel->isOperator(&client)) {
        client.enqueue(ERR_CHANOPRIVSNEEDED(client.getNick(), channel->getName()));
        return ;
    }
    const std::string &modes = msg.params[1];
    char sign = '+';
    char lastSign = 0;
    std::string applied;
    size_t argIndex = 2;
    std::string appliedParams;
    for (size_t i = 0; i < modes.size(); i++) {
        if (modes[i] == '+' || modes[i] == '-')
            sign = modes[i];
        else if (modes[i] == 'i') {
            if (channel->isInviteOnly() == (sign == '+')) // si déjà dans cet été -> ca ne fait rien 
                continue;
            channel->setInviteOnly(sign == '+');
            addMode(applied, lastSign, sign, modes[i]);
        }
        else if (modes[i] == 't') {
            if (channel->isTopicLocked() == (sign == '+')) // si déjà dans cet état -> ca ne fait rien 
                continue;
            channel->setTopicLocked(sign == '+');
            addMode(applied, lastSign, sign, modes[i]);
        }
        else if (modes[i] == 'k') {
            if (sign == '+') {
                if (argIndex == msg.params.size() || msg.params[argIndex].empty()) {
                    client.enqueue(ERR_NEEDMOREPARAMS(client.getNick(), "MODE"));
                    continue;
                }
                channel->setKey(msg.params[argIndex]);
                appliedParams += " " + msg.params[argIndex];
                argIndex++;
            }
            else {
                if (argIndex != msg.params.size())
                argIndex++;
                if(!channel->hasKey()) // si déjà dans cet état -> ça ne fait rien;
                    continue ;
                channel->removeKey();
            }
            addMode(applied, lastSign, sign, modes[i]);
        }
        else if (modes[i] == 'l') {
            if (sign == '+') {
                if (argIndex == msg.params.size()) {
                    client.enqueue(ERR_NEEDMOREPARAMS(client.getNick(), "MODE"));
                    continue;
                }
                std::string arg = msg.params[argIndex];
                argIndex++;
                int limit;
                if (!toInt(arg, limit) || limit <= 0)
                    continue;
                if(channel->hasLimit() && (limit == channel->getLimit())) // si déjà dans cet état -> ça ne fait rien;
                    continue ;
                channel->setLimit(limit);
                appliedParams += " " + toString(limit);
            }
            else {
                if (!channel->hasLimit())
                    continue;
                channel->removeLimit();
            }
            addMode(applied, lastSign, sign, modes[i]);
        }
        else if (modes[i] == 'o') {
            if (argIndex == msg.params.size()) {
                client.enqueue(ERR_NEEDMOREPARAMS(client.getNick(), "MODE"));
                continue;
            }
            std::string nick = msg.params[argIndex];
            argIndex++;
            Client *target = server.getClientByNick(nick);
            if (!target) {
                client.enqueue(ERR_NOSUCHNICK(client.getNick(), nick));
                continue ;
            }
            if (!channel->isMember(target)) {
                client.enqueue(ERR_USERNOTINCHANNEL(client.getNick(), target->getNick(), channel->getName()));
                continue;
            }
            if (channel->isOperator(target) == (sign == '+')) // si déjà dans cet été -> ca ne fait rien 
                continue;
            if (sign == '+')
                channel->addOperator(target);
            else
                channel->removeOperator(target);
            appliedParams += " " + target->getNick();
            addMode(applied, lastSign, sign, modes[i]);
        }
        else 
            client.enqueue(ERR_UNKNOWNMODE(client.getNick(), modes[i]));
    }
    if (!applied.empty())
        channel->broadcast(userMessage(client.getPrefix(), "MODE", channel->getName() + " " + applied + appliedParams), NULL);
}

// création de la map
static std::map<std::string, CommandHandler> buildCommandMap() {
    std::map<std::string, CommandHandler> commands;

    commands["JOIN"] = cmdJoin;
    commands["PART"] = cmdPart;
    commands["PRIVMSG"] = cmdPrivmsg;
    commands["NOTICE"] = cmdNotice;
    commands["NAMES"] = cmdNames;
    commands["LIST"] = cmdList;
    commands["TOPIC"] = cmdTopic;
    commands["KICK"] = cmdKick;
    commands["INVITE"] = cmdInvite;
    commands["MODE"] = cmdMode;
	commands["CAP"] = cmdCap;
	commands["PASS"] = cmdPass;
	commands["NICK"] = cmdNick;
	commands["USER"] = cmdUser;
	commands["PING"] = cmdPing;
	commands["PONG"] = cmdPong;
	commands["QUIT"] = cmdQuit;

    return commands;
}

// commmandes avant inscription, que JU va faire ne pas oublier de les ajouter dans ma map, attention il faut que ses fonctions aient la même signature que moi
static bool commandAuthorizeBeforeRegistration(std::string const &cmd) {
    if (cmd == "CAP" || cmd == "PASS" || cmd == "NICK" || cmd == "USER" || cmd == "QUIT")
        return true;
    return false;
}

void dispatch(Server &server, Client &client, Message const &msg) {
    static const std::map<std::string, CommandHandler> commands = buildCommandMap();
    if (msg.command.empty())
        return;
    std::map<std::string, CommandHandler>::const_iterator it = commands.find(msg.command);
    if (it == commands.end())
    {
        client.enqueue(ERR_UNKNOWNCOMMAND(client.getNick(), msg.command));
        return ;
    }
    if (!client.isRegistered() && !commandAuthorizeBeforeRegistration(msg.command))
    {
        client.enqueue(ERR_NOTREGISTERED(client.getNick()));
        return ;
    }      
    it->second(server, client, msg);  
}


