#include "webserv.hpp"

Client::Client(int fd, const ServerConfig& server) : _fd(fd), _server(&server), _state(READING), _request() {
	std::memset(readBuffer, 0, sizeof(readBuffer));
}

Client::~Client() {};

void Client::readData() {
	// Read data from the client socket and append it to the Request object
	if (!_request.readRequest(_fd, readBuffer)) {
		_state = CLOSED;
		close(_fd);
		return ;
	}
	// Wait until the full HTTP header is received ("\r\n\r\n")
	if (!_request.hasFullHeader()) {
		return ;
	}

	if (_request.getHeadersDone() == false) {
		// Parse method, path, HTTP version and headers
		if (!_request.parseRequest()) {
			_state = CLOSED;
			close(_fd);
			return ;
		}
		// Validate the HTTP request 
		if (!_request.requestValidation()) {
			std::cerr << "requestValidation FAILED for fd " << _fd << std::endl;
			std::cerr << "  method: " << _request.getMethod() << std::endl;
			std::cerr << "  path: " << _request.getPath() << std::endl;
			std::cerr << "  version: " << _request.getHttpVersion() << std::endl;
			std::cerr << "  headers:\n";
			for (std::multimap<std::string, std::string>::const_iterator it = _request.getHeaders().begin();
				it != _request.getHeaders().end(); ++it)
			{
				std::cerr << "    " << it->first << ": " << it->second << std::endl;
			}
			_state = CLOSED;
			close(_fd);
			return;
		}
	}

	if (_request.getHeaders().find("cookie") != _request.getHeaders().end())
		_request.parseCookies(_request.getHeaders().find("cookie")->second);

	// If the request includes a body with a known Content-Length, read and store it
	// Wait until the entire body has been received before continuing
	if (_request.hasBody() && _request.getBodyType() == CONTENT_LENGTH) {
		_request.extractBody();
		if (_request.bodyTooLarge()) {
        	std::cerr << "Content-Length overflow\n";
        	_state = CLOSED;
        	close(_fd);
        	return;
		}
		if (_request.getBody().size() > _server->client_max_body_size) {
			std::cerr << "Body too large\n";
			_state = CLOSED;
			close(_fd);
			return;
		}
    	if (!_request.isBodyComplete())
        	return;
	}
	// Handle chunked transfer encoding body
	if (_request.getBodyType() == CHUNKED) {
		if (!_request.parseChunkedBody()) {
			return ;
		}
	}
	_state = READY;
	std::cout << "----- Received Request -----" << std::endl;
	_request.printRequest();
	std::string filename = "." + _request.getPath();
	if (_state == READY) {
    	Response response(_request, *_server, _request.getHeaders(), _request.getBody());
    	std::string rawResponse = response.buildResponse();
    	const char *sendPtr = rawResponse.c_str();
		size_t remaining = rawResponse.size();
		while (remaining > 0)
		{
			ssize_t s = send(_fd, sendPtr, remaining, 0);
			if (s > 0)
			{
				sendPtr += s;
				remaining -= s;
			}
			else if (s == 0)
			{
				std::cerr << "send returned 0 for fd " << _fd << std::endl;
				_state = CLOSED;
				close(_fd);
				return;
			}
			else // s == -1
			{
				if (errno == EINTR)
					continue;
				std::cerr << "send failed for fd " << _fd << ", errno = " << errno << std::endl;
				_state = CLOSED;
				close(_fd);
				return;
			}
		}
    	_state = CLOSED;
	}
	_state = CLOSED;
}

int Client::getFd() const {
	return _fd;
}

ClientState Client::getState() const {
	return _state;
}

void Client::setState(ClientState newState) {
	this->_state = newState;
}
