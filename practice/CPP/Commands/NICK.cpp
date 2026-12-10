#include "Server.hpp"

/*
 *  認証系
*/
static std::string nicknameKey(std::string nickname)
{
    const std::string upper = "ABCDEFGHIJKLMNOPQRSTUVWXYZ[]\\^";
    const std::string lower = "abcdefghijklmnopqrstuvwxyz{}|~";
    for (std::size_t i = 0; i < nickname.size(); ++i)
    {
        const std::size_t pos = upper.find(nickname[i]);
        if (pos != std::string::npos)
            nickname[i] = lower[pos];
    }
    return nickname;
}


void Server::handle_nick_(Client& client, const std::vector<std::string>& params)
{
    if(params.empty() || params[0].empty())
	{
        std::string target = client.getNickname().empty() ? "*" : client.getNickname();
        send_reply_(client.getFd(),
            ":ft_irc 431 " + target + " :No nickname given");
        return;
    }

    const std::string &new_nick 			= params[0];
    const std::string target 				= client.getNickname().empty() ? "*" : client.getNickname();
    const std::string initial 				= "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz[]\\`_^{|}";


    if (new_nick.find_first_not_of(initial + "0123456789-") != std::string::npos ||
        initial.find(new_nick[0]) == std::string::npos)
    {
        send_reply_(client.getFd(), ":ft_irc 432 " + target + " :Erroneous nickname");
        return;
    }

    for (std::map<int, Client>::const_iterator it = _clients.begin(); it != _clients.end(); ++it)
	{
        if(it->first != client.getFd() && nicknameKey(it->second.getNickname()) == nicknameKey(new_nick))
		{
            std::string target = client.getNickname().empty() ? "*" : client.getNickname();
            
			send_reply_(client.getFd(),
                		":ft_irc 433 " + target + " " + new_nick +
						" :Nickname is already in use"
            );

            return;
        }
    }

    if (client.isRegistered() && client.getNickname() != new_nick)
        send_reply_(client.getFd(), ":" + client.getPrefix() + " NICK :" + new_nick);
		
    client.setNickname(new_nick);
    try_register_(client);
}