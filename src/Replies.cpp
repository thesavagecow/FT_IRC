#include "Replies.hpp"

static std::string numeric(const std::string &code, const std::string &nick, const std::string &rest) {
    std::string dest;
    if (nick.empty())
        dest = "*";
    else
        dest = nick;
    return (":" + SERVER_NAME + " " + code + " " + dest + " " + rest);
}

// INSCRIPTION & ACCUEIL
std::string RPL_WELCOME(const std::string &nick, const std::string &mask) {
    return (numeric("001", nick, ":Welcome to the " + SERVER_NAME + " Network, " + mask));
}

std::string RPL_YOURHOST(const std::string &nick) {
    return (numeric("002", nick, ":Your host is " + SERVER_NAME + ", running version " + SERVER_VERSION));
}

    // datetime doit être recupérée à la création du serveur dans le main avec ctime() (attention au \n).
std::string RPL_CREATED(const std::string &nick, const std::string &creationTime) {
    return (numeric("003", nick, ":This server was created " + creationTime));
}

std::string RPL_MYINFO(const std::string &nick) {
    return (numeric("004", nick, SERVER_NAME + " " + SERVER_VERSION + " o " + CHANNEL_MODES + " kol"));
}

std::string ERR_NOMOTD(const std::string &nick) {
    return (numeric("422", nick, ":MOTD File is missing"));
}

    // NICK (command)
std::string ERR_NONICKNAMEGIVEN(const std::string &nick) {
    return (numeric("431", nick, ":No nickname given"));
}

std::string ERR_ERRONEUSNICKNAME(const std::string &nick, const std::string &badNick) {
    return (numeric("432", nick, badNick + " :Erroneus nickname"));
}

std::string ERR_NICKNAMEINUSE(const std::string &nick, const std::string &badNick) {
    return (numeric("433", nick, badNick + " :Nickname is already in use"));
}

    // NUMERIC = avant inscription
std::string ERR_NOTREGISTERED(const std::string &nick) {
    return (numeric("451", nick, ":You have not registered"));
}

    // PASS & USER (command)
std::string ERR_NEEDMOREPARAMS(const std::string &nick, const std::string &cmd){
    return (numeric("461", nick, cmd + " :Not enough parameters"));
}

std::string ERR_ALREADYREGISTRED(const std::string &nick) {
    return (numeric("462", nick, ":You may not reregister"));
}

std::string ERR_PASSWDMISMATCH(const std::string &nick) {
    return (numeric("464", nick, ":Password incorrect"));
}

// COMMANDES GENERALES
std::string ERR_UNKNOWNCOMMAND(const std::string &nick, const std::string &cmd) {
    return (numeric("421", nick, cmd + " :Unknown command"));
}

std::string RPL_UMODEIS(const std::string &nick, const std::string &modes) {
    return (numeric("221", nick, modes));
}

std::string ERR_USERSDONTMATCH(const std::string &nick) {
    return (numeric("502", nick, ":Cant change mode for other users"));
}

// CANAUX INFORMATIONS
std::string RPL_CHANNELMODEIS(const std::string &nick, const std::string &channel, const std::string &modes, const std::string &params) {
    std::string rest = channel + " " + modes;
    if (!params.empty())
        rest += " " + params;
    return (numeric("324", nick, rest));
}

std::string RPL_CREATIONTIME(const std::string &nick, const std::string &channel, const std::string &creationTime) {
    return (numeric("329", nick, channel + " " + creationTime));
}

std::string RPL_NOTOPIC(const std::string &nick, const std::string &channel) {
    return (numeric("331", nick, channel + " :No topic is set"));
}

std::string RPL_TOPIC(const std::string &nick, const std::string &channel, const std::string &topic) {
    return (numeric("332", nick, channel + " :" + topic));
}

std::string RPL_INVITING(const std::string &nick, const std::string &target, const std::string &channel) {
    return (numeric("341", nick, target + " " + channel));
}

std::string RPL_NAMREPLY(const std::string &nick, const std::string &channel, const std::string &names) {
    return (numeric("353", nick, "= " + channel + " :" + names));
}

std::string RPL_ENDOFNAMES(const std::string &nick, const std::string &channel) {
    return (numeric("366", nick, channel + " :End of /NAMES list"));
}

std::string RPL_LISTSTART(const std::string &nick) {
    return (numeric("321", nick, "Channel :Users Name"));
}

std::string RPL_LIST(const std::string &nick, const std::string &channel, const std::string &visible, const std::string &topic) {
    return (numeric("322", nick, channel + " " + visible + " :" + topic));
}

std::string RPL_LISTEND(const std::string &nick) {
    return (numeric("323", nick, ":End of /LIST"));
}

// CANAUX & MESSAGES & ERREURS
std::string ERR_NOSUCHNICK(const std::string &nick, const std::string &target) {
    return (numeric("401", nick, target + " :No such nick/channel"));
}

std::string ERR_NOSUCHCHANNEL(const std::string &nick, const std::string &channel) {
    return (numeric("403", nick, channel + " :No such channel"));
}

std::string ERR_CANNOTSENDTOCHAN(const std::string &nick, const std::string &channel) {
    return (numeric("404", nick, channel + " :Cannot send to channel"));
}

std::string ERR_NORECIPIENT(const std::string &nick, const std::string &cmd) {
    return (numeric("411", nick, ":No recipient given (" + cmd + ")"));
}

std::string ERR_NOTEXTTOSEND(const std::string &nick) {
    return (numeric("412", nick, ":No text to send"));
}

std::string ERR_USERNOTINCHANNEL(const std::string &nick, const std::string &target, const std::string &channel) {
    return (numeric("441", nick, target + " " + channel + " :They aren't on that channel"));
}

std::string ERR_NOTONCHANNEL(const std::string &nick, const std::string &channel) {
    return (numeric("442", nick, channel + " :You're not on that channel"));
}

std::string ERR_USERONCHANNEL(const std::string &nick, const std::string &target, const std::string &channel) {
    return (numeric("443", nick, target + " " + channel + " :is already on channel"));
}

std::string ERR_CHANNELISFULL(const std::string &nick, const std::string &channel) {
    return (numeric("471", nick, channel + " :Cannot join channel (+l)"));
}

std::string ERR_UNKNOWNMODE(const std::string &nick, char mode) {
    return (numeric("472", nick, std::string(1, mode) + " :is unknown mode char to me"));
}

std::string ERR_INVITEONLYCHAN(const std::string &nick, const std::string &channel) {
    return (numeric("473", nick, channel + " :Cannot join channel (+i)"));
}

std::string ERR_BADCHANNELKEY(const std::string &nick, const std::string &channel) {
    return (numeric("475", nick, channel + " :Cannot join channel (+k)"));
}

std::string ERR_CHANOPRIVSNEEDED(const std::string &nick, const std::string &channel) {
    return (numeric("482", nick, channel + " :You're not channel operator"));
}

// MSG SANS NUMERIC
// pour préfix : envoyer client.getPrefix();
std::string userMessage(const std::string &prefix, const std::string &cmd, const std::string &params) {
    std::string msg = ":" + prefix + " " + cmd;
    if (!params.empty())
        msg += " " + params;
    return (msg);
}

std::string serverMessage(const std::string &cmd, const std::string &params) {
    std::string msg = ":" + SERVER_NAME + " " + cmd; 
    if (!params.empty())
        msg += " " + params;
    return (msg);
}