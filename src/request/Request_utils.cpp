#include "Request.hpp"

// Verify the presence of the Host header
bool Request::verifyHostHeader() const {
	return _headers.find("host") != _headers.end();
}

// Verify that the HTTP version is valid
bool Request::validateHTTPVersion() const {
	return _httpVersion == "HTTP/1.1";
}

void Request::printRequest() const {
	std::cout << "Method: " << _method << std::endl;
	std::cout << "Path: " << _path << std::endl;
	std::cout << "HTTP Version: " << _httpVersion << std::endl;
	std::cout << "Headers:" << std::endl;
	for (std::multimap<std::string, std::string>::const_iterator it = _headers.begin(); it != _headers.end(); ++it) {
		std::cout << it->first << ": " << it->second << std::endl;
	}
	std::cout << "Body: " << _body << std::endl << std::endl;
}