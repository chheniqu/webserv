#ifndef CLIENT_HPP
#define CLIENT_HPP

#include "Request.hpp"

enum ClientState {
	CLOSED,
	READING,
	READY
};

class Client {
	private:
		int					_fd;
		char				readBuffer[1024];
		ClientState			_state;
		Request				_request;
		const ServerConfig*	_server;
		std::string			writeBuffer;
		size_t				client_max_body_size;
	public:
		Client(int fd, const ServerConfig& server);
		~Client();

		void		readData();
		void 		sendData();
		void		setState(ClientState newState);
		void		printServerConfig(const ServerConfig& server);
		int			getFd() const;
		ClientState	getState() const;
};

#endif