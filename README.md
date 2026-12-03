*This project has been created as part of the 42 curriculum by jukeurme, jlabrous, lporrett.*

# ft_irc

## Description

ft_irc is an IRC (Internet Relay Chat) server written in C++98.
IRC is a text-based, real-time communication protocol. Clients connect to a server to exchange private messages and to join group channels.
The goal of this project is to implement our own IRC server, compatible with a real IRC client, in order to understand how standard network protocols work and how a server can handle many clients at once. 

### Overview

- Handles multiple clients simultaneously, with non-blocking I/O and a single poll() (or equivalent) for every operation (accept, read, write).
- No forking, no external libraries.
- Communication over TCP/IP (IPv4 or IPv6).
- Partial data is buffered and comands are rebuilt before being processed. 
-Outgoing data is buffered too, so a slow client never loses part of a message.
- Connection protected by a server password.
- Silent clients are detected: the server sends a PING after 300sc of inactivity and disconnects the client after 600sc without an answer.

### Supported features

- Capability negotiation(CAP).
- Authentication with the server password (PASS).
- Nickname and username registration (NICK, USER).
- keep the connection alive(PING/PONG).
- Leave the server(QUIT).
- Joining channels (JOIN).
- Leave one or more channels(PART).
- Private messages and channel messages (PRIVMSG), forwarded to every other member of the channel.
- Like PRIVMSG, but never triggers an automatic error reply(NOTICE).
- List the members of a channel(NAMES).
- List the existing channels(LIST).
- Channel operators and regular users.
- Channel operator commands:
    - KICK - eject a client from a channel.
    - INVITE - invite a client to channel.
    - TOPIC - view or change the channel topic.
    - MODE - change the channel mode:
        - i - set/remove invite-only channel.
        - t - set/remove the restriction of TOPIC to channel operators.
        - k - set/remove the channel key (password).
        - o - give/take channel operator privilege.
        - l - set/remove the user limit of the channel.

### Reference client

Our reference client is irssi. The server was tested with it from connection to disconnection, without any error. Raw tests were also run with nc.

## Instructions

The project is compiled with -Wall -Werror -Wextra -std=c++98.

### Compilation

#### To compile the project and generate the executable:

		make

#### To recompile from scratch:

		make re

#### To remove object files:

		make clean

#### To remove object files and the executable:

		make fclean
#### Bonus

        make bonus

#### Execution

        .ircserv <port> <password>
        
        - port - the port on wich the server listends for incoming IRC connections.
        - password - the password every client must provide to connect.

#### Connecting with irssi

        irssi -c 127.0.0.1 -p 6667 -w secret -n alice

        then, inside irssi 

        /join #test
        /msg bob hello
        /topic #test Welcome!
        /mode #test +i
        /invite bob #test
        /kick #test bob
        /quit

#### Connecting with nc

        nc 127.0.0.1 6667

        then, with nc

        PASS secret
        NICK bob
        USER bob 0 * :Bob
        JOIN #test
        PRIVMSG #test :hello everyone


## Resources

https://datatracker.ietf.org/doc/html/rfc1459
https://datatracker.ietf.org/doc/html/rfc2812
https://beej.us/guide/bgnet/
https://modern.ircdocs.horse/

### Use of AI

As required by the subject, here is the disclosure of AI usage for this project:

I used AI tools strictly as a learning assistant and private tutor to deepen my understanding of C fundamentals.

- **Conceptual Learning:** Clarifying concepts around TCP, non-blocking sockets, poll(), input and output buffers, IRC message format, numeric replies and the registration sequence.
- **Documentation:** We used these explanations to build our own comprehensive course notes on Notion, ensuring we retained the knowledge for future projects.

