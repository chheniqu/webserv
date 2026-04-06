#include "webserv.hpp"

void Client::printServerConfig(const ServerConfig& server) {
	std::cout << "Server Config:\n";
	std::cout << "-------------------------\n";
	std::cout << "Host: " << server.host << "\n";
	std::cout << "Port: " << server.port << "\n";
	std::cout << "Client max body size: " << server.client_max_body_size << "\n";

	std::cout << "Root: " << server.root << "\n";

	std::cout << "Server Names: ";
	for (size_t i = 0; i < server.server_name.size(); ++i) {
		std::cout << server.server_name[i];
		if (i != server.server_name.size() - 1) std::cout << ", ";
	}
	std::cout << "\n";

	std::cout << "Index files: ";
	for (size_t i = 0; i < server.index.size(); ++i) {
		std::cout << server.index[i];
		if (i != server.index.size() - 1) std::cout << ", ";
	}
	std::cout << "\n";

	std::cout << "Listens:\n";
	for (size_t i = 0; i < server.listens.size(); ++i) {
		std::cout << "  " << server.listens[i].first << ":" << server.listens[i].second << "\n";
	}

	std::cout << "Error Pages:\n";
	for (std::map<int, std::string>::const_iterator it = server.error_pages.begin(); it != server.error_pages.end(); ++it) {
		std::cout << "  " << it->first << " -> " << it->second << "\n";
	}

	std::cout << "Locations:\n";
	for (size_t i = 0; i < server.locations.size(); ++i) {
		std::cout << "  Location " << i << ": " << server.locations[i].getPath() << "\n";
	}
	std::cout << "-------------------------\n";
}