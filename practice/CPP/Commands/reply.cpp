#include "Server.hpp"


void Server::send_reply_(int fd, const std::string& line)
{
    std::map<int, Client>::iterator it = _clients.find(fd);

    if (it != _clients.end())
        it->second.getSendBuffer().append(line + "\r\n");
}
