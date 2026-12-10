#include "Server.hpp"


void Server::handle_user_(Client& client, const std::vector<std::string>& params)
{
    if (client.isRegistered())
	{
        send_reply_(client.getFd(),
            		":ft_irc 462 " + client.getNickname() + " :You may not reregister"
		);

        return;
    }

    if (params.size() < 4 || params[0].empty())
	{
        std::string target = client.getNickname().empty() ? "*" : client.getNickname();
        send_reply_(
            		client.getFd(),
            		":ft_irc 461 " + target + " USER :Not enough parameters"
        );

        return;
    }

    client.setUsername(params[0]);
    client.setRealname(params[3]);

    try_register_(client);
}