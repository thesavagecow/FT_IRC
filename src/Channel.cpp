#include "Channel.hpp"
#include "Utils.hpp"
#include "Client.hpp"

Channel::Channel(const std::string &name) : name_(name), creationTime_(time(NULL)), limit_(0), inviteOnly_(false), topicLocked_(false) {

}

Channel::~Channel() {

}

const std::string &Channel::getName() const {
    return name_;
}

// renvoie la date de création du canal (pour le num 329)
time_t Channel::getCreationTime() const {
    return creationTime_;
}

// renvoie la limite de membres du canal ( 0 = no limit)
int Channel::getLimit() const {
    return limit_;
}

// verifier si le canal est en +i (il faut une invitation pour entrer)
bool Channel::isInviteOnly() const {
    return inviteOnly_;
}

// verifier si le canal est en +t (seulement les operators (@) peuvent changer le topic)
bool Channel::isTopicLocked() const {
    return topicLocked_;
}

// ajouter un membre au canal. (le set ne garde pas de doublon, si on ajoute 2x le même client ça fait rien)
void Channel::addMember(Client *client) {
    members_.insert(client);
}

// supprimer un membre du canal et de la liste des opérateurs (retirer une 2ème x ne fait rien grâce à set)
void Channel::removeMember(Client *client) {
    members_.erase(client);
    operators_.erase(client);
}

// verifier si un client fait déjà partie du canal
bool Channel::isMember(Client *client) const {
    return members_.count(client);
}

// vérifier s'il n'ya plus aucun membre dans le canal (le serveur doit le détruire)
bool Channel::isEmpty() const {
    return members_.empty();
}

// renvoie le nombre de membres dans le canal (pour vérifier la limite d'un canal (+l))
size_t Channel::getMemberCount() const {
    return members_.size();
}

const std::set<Client *>   &Channel::getMembers() const {
    return members_;
}

// donne le statut d'opérateur à un client DEJA membre du canal
void Channel::addOperator(Client *client) {
    if (isMember(client))
        operators_.insert(client);
}

// retirer le statut d'opérateur d'un client qui RESTERA quand même membre
void Channel::removeOperator(Client *client) {
    operators_.erase(client);
}

// verifier si le membre est opérateur dans le canal
bool Channel::isOperator(Client *client) const {
    return operators_.count(client);
}

// renvoie le sujet du canal (vide s'il n' ya pas de topic)
const std::string &Channel::getTopic() const {
    return topic_;
}

// remplace le sujet du canal, si le sujet est vide, ça efface l'ancien
void Channel::setTopic(const std::string &topic) {
    topic_ = topic;
}

// verifier si le canal a un sujet
bool Channel::hasTopic() const {
    return !topic_.empty();
}

// mettre le canal en mode +i (paramatré le canal pour que les membres ne soient qu'invités)
void Channel::setInviteOnly(bool on) {
    inviteOnly_ = on;
}

// mettre le canal en mode +t (seulement les opé peuvent changer le sujet)
void Channel::setTopicLocked(bool on) {
    topicLocked_ = on;
}


// pose une clé sur le canal (mot de passe pour le canal) +k
void Channel::setKey(const std::string &key) {
    key_ = key;
}

// Enelver la clé (le mot de pass) -k
void Channel::removeKey() {
    key_.clear();
}

// renvoie le mot de passe (chaine vide s'il n'yen a pas ) c'est MODE qui décide de montrer ou non, on ne le montre pas aux non-membres
const std::string &Channel::getKey() const {
    return key_;
}

// vérifier si le canal a un mot de passe
bool Channel::hasKey() const {
    return !key_.empty();
}

// mettre une limite de membre au canal (+l)
void Channel::setLimit(int limit) {
    limit_ = limit;
}

// supprimer la limite (-l) 
void Channel::removeLimit() {
    limit_ = 0;
}

// verifie si le canal a une limite de membre
bool Channel::hasLimit() const {
    return limit_ > 0;
}

// Note qu'un pseudo est invité (INVITE), on garde le pseudo en miniscule ce n'est pas encore un membre
void Channel::invite(const std::string &nick) {
    invited_.insert(ircToLower(nick));
}

// verifie si le pseudo a été invité ou non
bool Channel::isInvited(const std::string &nick) const {
    return invited_.count(ircToLower(nick)) != 0;
}

// retrait de l'invitation dans le canal
void Channel::removeInvite(const std::string &nick) {
    invited_.erase(ircToLower(nick));
}

// Construction de la chaîne pour les modes actifs (+itkl) pour le num 324
std::string Channel::getModeString() const {
    std::string mode = "+";

    if (isInviteOnly())
        mode += 'i';
    if (isTopicLocked())
        mode += 't';
    if (hasKey())
        mode += 'k';
    if (hasLimit())
        mode += 'l';
    return mode;
}

// construit les arguments des mdoes k et l (key & limit) par ex : +k secret 5
std::string Channel::getModeParams() const {
    std::string modeparams = "";
    if (hasKey())
        modeparams += key_;
    if (hasLimit())
    {
        if (!modeparams.empty())
            modeparams += " ";
        modeparams += toString(limit_);
    }
    return modeparams;
}

// renvoie la liste des noms des membres en précisant les opérateurs avec @ devant le nom
std::string Channel::getNamesList() const {
    std::string names;
    
    for (std::set<Client *>::const_iterator   it = members_.begin(); it != members_.end(); it++) {
        if (!names.empty())
            names += ' ';
        if (isOperator(*it))
            names += '@';
        names += (*it)->getNick();
    }
    return names;
}

// envoie une ligne à tous les membres du canal sauf "exclude".
void Channel::broadcast(const std::string &message, Client *exclude) const {
    for (std::set<Client *>::const_iterator it = members_.begin(); it != members_.end(); it++) {
        if (*it != exclude)
            (*it)->enqueue(message);
    }
}

// vérfication du nom du canal
bool isValidChannelName(const std::string &name) {
    if (name.empty())
        return false;
    if (name[0] != '#' && name[0] != '&')
        return false;
    if (name.size() < 2)
        return false;
    if (name.size() > 50)
        return false;
    for (size_t i = 1; i < name.size(); i++) {
        if (name[i] == ' ' || name[i] == ',' || name[i] == '\a')
            return false;
    }
    return true;
}
