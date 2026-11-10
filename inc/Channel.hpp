#ifndef CHANNEL_HPP
# define CHANNEL_HPP

# include <string>
# include <set> 
# include <ctime>

class Client;

class Channel {
    private:
        std::string             name_;
        std::string             topic_;
        time_t                  creationTime_;
        std::string             key_;
        int                     limit_;
        bool                    inviteOnly_;
        bool                    topicLocked_;
        std::set<Client *>      members_;
        std::set<Client *>      operators_;
        std::set<std::string>   invited_;
        
        // copie interdite d'un canal
        Channel(const Channel &other);
        Channel &operator=(const Channel &other);

    public:
        Channel(const std::string &name);
        ~Channel();
        const std::string   &getName() const;
        time_t              getCreationTime() const;
        int                 getLimit() const;
        bool                isInviteOnly() const;
        bool                isTopicLocked() const;

        void                addMember(Client *client);
        void                removeMember(Client *client);
        bool                isMember(Client *client) const;
        bool                isEmpty() const;
        size_t                      getMemberCount() const;
        const std::set<Client *>    &getMembers() const;

        void                addOperator(Client *client);
        void                removeOperator(Client *client);
        bool                isOperator(Client *client) const;

        const std::string   &getTopic() const;
        void                setTopic(const std::string &topic);
        bool                hasTopic() const;

        void                setInviteOnly(bool on);
        void                setTopicLocked(bool on);
        
        void                setKey(const std::string &key);
        void                removeKey();
        const std::string   &getKey() const;
        bool                hasKey() const;
        void                setLimit(int limit);
        void                removeLimit();
        bool                hasLimit() const;

        void                invite(const std::string &nick);
        bool                isInvited(const std::string &nick) const;
        void                removeInvite(const std::string &nick);

        std::string          getModeString() const;
        std::string          getModeParams() const;
        std::string          getNamesList() const;
        
        void                 broadcast(const std::string &message, Client *exclude) const;
};

bool                 isValidChannelName(const std::string &name);

#endif
