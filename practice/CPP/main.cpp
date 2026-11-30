#include "Server.hpp"

#include <iostream>
#include <sstream>
#include <exception>
#include <signal.h>

int main(int argc, char **argv)
{
	if (argc != 2)
	{
		std::cerr << "Usage: ./mini_serv <port>"
				  << std::endl;
		return 1;
	}

	std::stringstream iss(argv[1]);
	int port;
	char extra;
	if (!(iss >> port)
		|| (iss >> extra)
		|| port < 1
		|| port > 65535)
	{
		std::cerr << "Invalid port" << std::endl;
		return 1;
	}

	if (signal(SIGPIPE, SIG_IGN) == SIG_ERR)
	{
		std::cerr << "signal failed" << std::endl;
		return 1;
	}

	try
	{
		Server server(port);
		server.run();
	}
	catch(const std::exception& e)
	{
		std::cerr << "Error: "
				  << e.what()
				  << std::endl;
		return 1;
	}
	return 0;
}