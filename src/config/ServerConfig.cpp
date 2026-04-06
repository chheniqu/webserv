#include "webserv.hpp"

ServerConfig::ServerConfig() : host("0.0.0.0"), port(80), client_max_body_size(1024 * 1024) {}

void	ServerConfig::storeListen(const std::string& line)
{
	std::string 		keyword, str;
	std::istringstream  iss(line);

	iss >> keyword >> str;
	host = "0.0.0.0";
	size_t				separator = str.find(':');
	if (separator != std::string::npos)
	{
		host = str.substr(0, separator);
		std::string	port_str = str.substr(separator + 1);
		port = atoi(port_str.c_str());
	}
	else
		port = atoi(str.c_str());
	listens.push_back(std::make_pair(host, port));
}

void ServerConfig::storeServerName(const std::string& line)
{
	std::istringstream  iss(line);
	std::string         keyword, serverName;
	iss >> keyword;
	server_name.clear();
	while (iss >> serverName)
	{
		server_name.push_back(serverName);
	}
}

void	ServerConfig::storeClientMaxBodySize(const std::string& line)
{
		std::istringstream  iss(line);
		std::string			keyword, raw_size;
		iss >> keyword >> raw_size;
		size_t	number = atoi(raw_size.c_str());
		char	suffix = raw_size[raw_size.size() - 1];
		if (suffix == 'M' || suffix == 'm')
			number *= 1024 * 1024;
		else if (suffix == 'K' || suffix == 'k')
			number *= 1024;
		else if (suffix == 'G' || suffix == 'g')
			number *= 1024 * 1024 * 1024;
		client_max_body_size = number;
}

void	ServerConfig::storeErrorPage(const std::string& line)
{
	int							code;
	std::string					keyword, path, str;
	std::istringstream			iss(line);
	std::vector<std::string>	tmp;

	iss >> keyword;
	while (iss >> str)
		tmp.push_back(str);
	path = tmp.back();
	for (size_t i = 0; i < tmp.size() - 1; i++)
	{
		code = atoi(tmp[i].c_str());
		error_pages[code] = path;
	}
}

void ServerConfig::storeIndex(const std::string& line)
{
	std::istringstream	iss(line);
	std::string			keyword, str;
	iss >> keyword;
	index.clear();
	while (iss >> str)
		index.push_back(str);
}

void ServerConfig::storeRoot(const std::string& line)
{
	std::istringstream	iss(line);
	std::string			keyword, path;
	iss >> keyword >> path;
	root = path;
}

void	ServerConfig::applyDefaults(const GlobalConfig& global)
{
	if (client_max_body_size == 1024 * 1024)
		client_max_body_size = global.client_max_body_size;
	if (error_pages.empty())
		error_pages = global.default_error_pages;
}

std::string	LocationConfig::getPath() const
{
	return (root);
}

ServerConfig::~ServerConfig() {}