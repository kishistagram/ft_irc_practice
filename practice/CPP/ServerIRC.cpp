#include "Server.hpp"
#include "Message.hpp"
#include <iostream>
#include <cctype>

void Server::debugMessage(const Message &msg)
{
    // Normalize command
    const std::string command = normalizeCommand(msg.get_command());

	std::cout << "========== Message ==========" << std::endl;

	std::cout << "Prefix: "
				<< msg.get_prefix() << std::endl;

	std::cout << "Command: "
				<< msg.get_command() << std::endl;

	const std::vector<std::string> &params = msg.get_params();

	for (std::size_t i = 0; i < params.size(); ++i)
	{
		std::cout << "Params[" << i << "]: ";

		if (command == "PASS")
			std::cout << "********";
		else
			std::cout << params[i];

		std::cout << std::endl;
	}
}

// ============================================================
// 1. Command Dispatcher
// ============================================================

void Server::handleCommand(int fd, const Message &msg)
{
    // Find client
    std::map<int, Client>::iterator it = _clients.find(fd);

    if (it == _clients.end())
        return;

    // Get command
    std::string command = normalizeCommand(msg.get_command());

    // Ignore empty commands
    if (command.empty())
        return;

    // Normalize command to uppercase
    for (std::size_t i = 0; i < command.size(); ++i)
    {
        command[i] = static_cast<char>(
            std::toupper(static_cast<unsigned char>(command[i])));
    }

    // Dispatch commands
    if (command == "PASS")
        std::cout << "Execute PASS" << std::endl;
    else if (command == "NICK")
        std::cout << "Execute NICK" << std::endl;
    else if (command == "USER")
        std::cout << "Execute USER" << std::endl;
    else if (command == "PING")
        std::cout << "Execute PING" << std::endl;
    else if (command == "PONG")
        std::cout << "Execute PONG" << std::endl;
    else if (command == "JOIN")
        std::cout << "Execute JOIN" << std::endl;
    else if (command == "PRIVMSG")
        std::cout << "Execute PRIVMSG" << std::endl;
    else if (command == "PART")
        std::cout << "Execute PART" << std::endl;
    else if (command == "QUIT")
        std::cout << "Execute QUIT" << std::endl;
    else if (command == "KICK")
        std::cout << "Execute KICK" << std::endl;
    else if (command == "INVITE")
        std::cout << "Execute INVITE" << std::endl;
    else if (command == "TOPIC")
        std::cout << "Execute TOPIC" << std::endl;
    else if (command == "MODE")
        std::cout << "Execute MODE" << std::endl;
    else
        std::cout << "Unknown command: " << command << std::endl;
}

std::string Server::normalizeCommand(const std::string &command)
{
    std::string normalized = command;

    for (std::size_t i = 0; i < normalized.size(); ++i)
    {
        normalized[i] = static_cast<char>(
            std::toupper(
                static_cast<unsigned char>(normalized[i])));
    }
    return (normalized);
}

// ============================================================
// 2. Authentication & Registration
// ============================================================

// TODO: handlePass()
// TODO: handleNick()
// TODO: handleUser()
// TODO: tryRegister()

// ============================================================
// 3. Server Reply
// ============================================================

// TODO: sendReply()

// ============================================================
// 4. Connection Management
// ============================================================

// TODO: handlePing()
// TODO: handleQuit()

// ============================================================
// 5. Messaging
// ============================================================

// TODO: handlePrivmsg()

// ============================================================
// 6. Channel Commands
// ============================================================

// TODO: handleJoin()
// TODO: handlePart()
// TODO: handleKick()
// TODO: handleInvite()
// TODO: handleTopic()
// TODO: handleMode()