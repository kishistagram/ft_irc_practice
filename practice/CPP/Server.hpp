#ifndef SERVER_HPP
#define SERVER_HPP

#include "Client.hpp"
#include "Message.hpp"

#include <vector>
#include <map>
#include <string>
#include <poll.h>

class Server
{
	private:
		int							_listenFd;
		int							_nextId;
		std::string					_password;
		std::vector<struct pollfd> 	_pollFds;
		std::map<int, Client>		_clients;

		Server(const Server &other);
		Server &operator=(const Server &other);

		// ========================================
		// Network Core (ServerCore.cpp)
		// ========================================
		// Socket 初期化
		void initSocket(int port);

		// Socket初期化のヘルパ関数
		void createSocket();
		void setReuseAddr();
		void bindSocket(int port);
		void listenSocket();

		// common socket operations 
		void setNonBlocking(int fd);
		// Poll management
		void registerPollfd(int fd);

		// Event loop helpers
		void setPollEvents();
		void executePollAndSetRevents();
		void processRevents();

		// Event handlers
		void handleListenEvents(short revents);
		void handleClientEvent(int fd, short revents);


		// 新規Clientの受付処理
		void acceptClient();
		int acceptConnection();
		void registerClient(int fd);


		void receiveData(int fd);
		void sendData(int fd);
		
		// Clientの削除系関数
		void removeClient(int fd);
		void unregisterPollfd(int fd);


		void processMessages(int fd);
		void broadcast(int authorFd, const std::string &message);


		// DEBUG
		static void debugPollEvent(int fd, short revents);
		static void debugSocketBuffer(int fd);

		// ========================================
		// IRC Protocol (ServerIRC.cpp)
		// ========================================
		// Command Dispatcher
		void handleCommand(int fd, const Message &msg);
		
		// Authentication & Registration
		void handlePass(Client &client, const std::vector<std::string> &params);
		void handleNick(Client &client, const std::vector<std::string> &params);
		void handleUser(Client &client, const std::vector<std::string> &params);
		void tryRegister(Client &client);

		// Server Reply
		void sendReply(int fd, const std::string &line);

		// Connection Management
		void handlePing(Client &client, const std::vector<std::string> &params);


		// 
		static std::string normalizeCommand(const std::string &command);

		// debug
		static void debugMessage(const Message &msg);


	public:
		Server(int port, std::string password);
		~Server();

		void run();
};

#endif