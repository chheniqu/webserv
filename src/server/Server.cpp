#include "webserv.hpp"
#include <arpa/inet.h>

Server::Server() : _isRunning(false) {};

// Initialize the server by creating a listening TCP socket, configuring it, 
// binding it to a port and a network interface
void	Server::setupServerSockets()
{
	for (size_t	i = 0; i < _config.servers.size(); i++)
	{
		for (size_t j = 0; j < _config.servers[i].listens.size(); j++)
		{
			// Create a TCP socket for the server (IPv4)
			int serv_socket = socket(AF_INET, SOCK_STREAM, 0); // AF_INET = IPv4, SOCK_STREAM = TCP
			if (serv_socket < 0)
				throw std::runtime_error("socket failed");

			// Set socket options to allow immediate reuse of the port after the server closes
			int opt = 1;
			setsockopt(serv_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

			// Define server address
			sockaddr_in serverAddr;
			memset(&serverAddr, 0, sizeof(serverAddr));
			serverAddr.sin_family = AF_INET;
			serverAddr.sin_port = htons(getServerPort(i, j));
			serverAddr.sin_addr.s_addr = inet_addr(getServerHost(i, j).c_str());

			// Bind the socket to the specified IP address and port
			if (bind(serv_socket, (sockaddr*)&serverAddr, sizeof(serverAddr)) < 0)
				throw std::runtime_error("bind failed");

			// Put the socket in listening mode with a backlog of 5 connections
			if (listen(serv_socket, 5) < 0)
				throw std::runtime_error("listen failed");

			// Prepare the poll structure to watch the server socket for incoming connections
			struct pollfd pfd;
			pfd.fd = serv_socket; // File descriptor to monitor
			pfd.events = POLLIN; // Notify when data is available to read (new connections)
			pfd.revents = 0; // Initialize returned events to 0
			_serverSocket.push_back(serv_socket); // Add the server socket to the _serverSocket list
			_fds.push_back(pfd); // Add the server socket to the poll list
			_serverConfigMap[serv_socket] = &_config.servers[i]; // Map this server socket FD to its ServerConfig
		}
	}
}

void Server::init()
{
	setupServerSockets();
	_isRunning = true;
	printListeningServers();
}

// Main loop of the server: waits for events on monitored file descriptors using poll()
void Server::run()
{
	while (_isRunning)
	{
		// Wait for events on the monitored sockets (-1 = wait indefinitely)
		int activity = poll(_fds.data(), _fds.size(), -1);
		if (activity < 0)
		{
			// if SIGINT detected
			if (errno == EINTR)
					continue;
			throw std::runtime_error("poll failed");
		}
		// Iterate over all monitored file descriptors
		for (size_t i = 0; i < _fds.size(); ++i)
		{
			if (!(_fds[i].revents & POLLIN))
				continue;
			// Check if this fd is a server socket
			// if yes, either a new client is trying to connect or an existing client sent data
			bool is_server = (std::find(_serverSocket.begin(), _serverSocket.end(), _fds[i].fd) != _serverSocket.end());
			if (is_server)
			{
    			const ServerConfig& serverConfig = *_serverConfigMap[_fds[i].fd];
				handleNewConnection(_fds[i].fd, serverConfig);
			}
			else
			{
				// Find the client corresponding to this fd
				for (size_t j = 0; j < _Clients.size(); j++)
				{
					if (_Clients[j].getFd() == _fds[i].fd)
					{
						_Clients[j].readData();
						break ;
					}
				}
			}
		}
		cleanupClosedClients();
	}
}

void Server::handleNewConnection(int server_socket, const ServerConfig& server) {
	// Accept a new client connection on the server socket
	int clientSocket = accept(server_socket, NULL, NULL);
	if (clientSocket < 0)
		throw std::runtime_error("accept failed");
	std::cout << "New client connected: " << clientSocket << std::endl;

	// Prepare a pollfd structure for this client
	struct pollfd client_pfd;
	client_pfd.fd = clientSocket;
	client_pfd.events = POLLIN; // Notify when the client sends data
	client_pfd.revents = 0;
	// Add this client socket to the list monitored by poll()
	_fds.push_back(client_pfd);

	// Create a Client object for this new connection
	Client newClient(clientSocket, server);
	// newClient.printServerConfig(server);
	_Clients.push_back(newClient);
}

void Server::cleanupClosedClients() {
	for (size_t i = 0; i < _Clients.size(); ++i) {
		if (_Clients[i].getState() == CLOSED) {
			int fd = _Clients[i].getFd();
			std::cout << "Cleaning client fd " << fd << "." << std::endl;
			close(fd);
			for (size_t j = 0; j <_fds.size(); j++) {
				if (_fds[j].fd == fd) {
					_fds.erase(_fds.begin() + j);
					break ;
				}
			}	
			_Clients.erase(_Clients.begin() + i);
			--i;
		}
	}
}

void Server::stop() {
	_isRunning = false;
}

Server::~Server() {
	for (size_t i = 0; i < _serverSocket.size(); i++)
	{
		if (_serverSocket[i] != -1)
			close(_serverSocket[i]);
	}
}