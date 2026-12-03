#ifndef REPLIES_HPP
# define REPLIES_HPP

# include <string>

const std::string SERVER_NAME = "ircserv";
const std::string SERVER_VERSION = "1.0";
const std::string CHANNEL_MODES = "itkol";

        // INSCRIPTION & ACCUEIL
// NUMERIC = Bienvenue (inscription)
std::string RPL_WELCOME(const std::string &nick, const std::string &mask);
std::string RPL_YOURHOST(const std::string &nick);
std::string RPL_CREATED(const std::string &nick, const std::string &creationTime);
std::string RPL_MYINFO(const std::string &nick);
std::string ERR_NOMOTD(const std::string &nick);

// NUMERIC = NICK (command)
std::string ERR_NONICKNAMEGIVEN(const std::string &nick);
std::string ERR_ERRONEUSNICKNAME(const std::string &nick, const std::string &badNick);
std::string ERR_NICKNAMEINUSE(const std::string &nick, const std::string &badNick);

// NUMERIC = avant inscription
std::string ERR_NOTREGISTERED(const std::string &nick);

// NUMERIC = PASS & USER (command)
std::string ERR_NEEDMOREPARAMS(const std::string &nick, const std::string &cmd);
std::string ERR_ALREADYREGISTRED(const std::string &nick);
std::string ERR_PASSWDMISMATCH(const std::string &nick);

        // COMMANDES GENERALES
std::string ERR_UNKNOWNCOMMAND(const std::string &nick, const std::string &cmd);
std::string RPL_UMODEIS(const std::string &nick, const std::string &modes);
std::string ERR_USERSDONTMATCH(const std::string &nick);

        // CANAUX INFORMATIONS
std::string RPL_CHANNELMODEIS(const std::string &nick, const std::string &channel, const std::string &modes, const std::string &params);
std::string RPL_CREATIONTIME(const std::string &nick, const std::string &channel, const std::string &creationTime);
std::string RPL_NOTOPIC(const std::string &nick, const std::string &channel);
std::string RPL_TOPIC(const std::string &nick, const std::string &channel, const std::string &topic);
std::string RPL_INVITING(const std::string &nick, const std::string &target, const std::string &channel);
std::string RPL_NAMREPLY(const std::string &nick, const std::string &channel, const std::string &names);
std::string RPL_ENDOFNAMES(const std::string &nick, const std::string &channel);
std::string RPL_LISTSTART(const std::string &nick);
std::string RPL_LIST(const std::string &nick, const std::string &channel, const std::string &visible, const std::string &topic);
std::string RPL_LISTEND(const std::string &nick);

        // CANAUX & MESSAGES & ERREURS
std::string ERR_NOSUCHNICK(const std::string &nick, const std::string &target);
std::string ERR_NOSUCHCHANNEL(const std::string &nick, const std::string &channel);
std::string ERR_CANNOTSENDTOCHAN(const std::string &nick, const std::string &channel);
std::string ERR_NORECIPIENT(const std::string &nick, const std::string &cmd);
std::string ERR_NOTEXTTOSEND(const std::string &nick);
std::string ERR_USERNOTINCHANNEL(const std::string &nick, const std::string &target, const std::string &channel);
std::string ERR_NOTONCHANNEL(const std::string &nick, const std::string &channel);
std::string ERR_USERONCHANNEL(const std::string &nick, const std::string &target, const std::string &channel);
std::string ERR_CHANNELISFULL(const std::string &nick, const std::string &channel);
std::string ERR_UNKNOWNMODE(const std::string &nick, char mode);
std::string ERR_INVITEONLYCHAN(const std::string &nick, const std::string &channel);
std::string ERR_BADCHANNELKEY(const std::string &nick, const std::string &channel);
std::string ERR_CHANOPRIVSNEEDED(const std::string &nick, const std::string &channel);


        // MSG SANS NUMERIC
std::string userMessage(const std::string &prefix, const std::string &cmd, const std::string &params);
std::string serverMessage(const std::string &cmd, const std::string &params);

#endif