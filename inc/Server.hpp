#ifndef SERVER_HPP
#define SERVER_HPP

#include "Client.hpp"
#include "Request.hpp"
#include "ServerConfig.hpp"

class Server {
	private:		
		bool				_isRunning;
		GlobalConfig		_config;
		std::vector<pollfd>	_fds;
		std::vector<int>	_serverSocket;
		std::vector<Client>	_Clients;
		std::map<int, const ServerConfig*> _serverConfigMap; 

		void handleNewConnection(int server_socket, const ServerConfig& server);
		void handleClientData(size_t index);
		void printListeningServers() const;

	public:
		Server();
		~Server();
		void		init();
		void		run();
		void		stop();
		void		cleanupClosedClients();
		void		setupServerSockets();
		
		void		setConfig(const GlobalConfig& config);
		int			getServerPort(size_t index_serv, size_t index_listen) const;
		std::string	getServerHost(size_t index_serv, size_t index_listen) const;
		std::string	getServerName(size_t index_serv, size_t index_name) const;
};

#endif