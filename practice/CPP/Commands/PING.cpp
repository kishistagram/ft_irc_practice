#include "Server.hpp"

void Server::handle_ping_(Client& client, const std::vector<std::string>& params) 
{
    if (params.empty() || params[0].empty())
	{
        send_reply_(client.getFd(),
					":ft_irc 409 " + client.getNickname() + " :No origin specified"
		);
        
		return;
    }

    send_reply_(client.getFd(), ":ft_irc PONG ft_irc :" + params[0]);
}