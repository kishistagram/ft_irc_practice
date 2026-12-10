#include "Server.hpp"


void Server::try_register_(Client& client) 
{
    if(client.isRegistered())
        return;

    if(client.isAuthenticated() &&
        !client.getNickname().empty() &&
        !client.getUsername().empty())
    {
        client.setRegistered(true);
		
        send_reply_(
            client.getFd(),
            ":ft_irc 001 " + client.getNickname() + 
			" :Welcome to the Internet Relay Network " + client.getPrefix()
        );
    }
}