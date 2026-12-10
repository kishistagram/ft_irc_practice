#include "Server.hpp"


void Server::handle_pass_(Client& client, const std::vector<std::string>& params)
{
    if(client.isRegistered())
	{
        send_reply_(client.getFd(),
            	":ft_irc 462 " + client.getNickname() + 
				" :You may not reregister"
        );
        return;
    }

    if(params.empty())
	{
        send_reply_(client.getFd(),
            	":ft_irc 461 * PASS :Not enough parameters"
        );
        return;
    }
    if(params[0] == _password)
	{
        client.setAuthenticated(true);
        try_register_(client);
    } 
	else 
	{
        client.setAuthenticated(false);
        send_reply_(client.getFd(),
            	":ft_irc 464 * :Password incorrect"
        );
    }
}