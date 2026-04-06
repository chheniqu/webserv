#include "webserv.hpp"

int	Server::getServerPort(size_t index_serv, size_t index_listen) const
{
	if (_config.servers.empty())
		return (-1);

	if (_config.servers[index_serv].listens.empty())
		return (-1);

	return (_config.servers[index_serv].listens[index_listen].second);
}

std::string	Server::getServerHost(size_t index_serv, size_t index_listen) const
{
	if (_config.servers.empty())
		return ("");

	if (_config.servers[index_serv].listens.empty())
		return ("");
	return (_config.servers[index_serv].listens[index_listen].first);
}

std::string	Server::getServerName(size_t index_serv, size_t index_name) const
{
	if (_config.servers.empty())
		return ("");
	if (_config.servers[index_serv].server_name.empty())
		return ("undefined");
	return (_config.servers[index_serv].server_name[index_name]);
}

void	Server::setConfig(const GlobalConfig& config)
{
	_config = config;
}

void	Server::printListeningServers() const
{
	for (size_t i = 0; i < _config.servers.size(); i++)
	{
		// Get The main name
		std::string mainName = "";
		if (!_config.servers[i].server_name.empty())
			mainName = getServerName(i, 0);
		// Get the other names if they exist
		std::string otherNames = "";
		if (_config.servers[i].server_name.size() > 1)
		{
			otherNames = "(";
			for (size_t k = 1; k < _config.servers[i].server_name.size(); k++)
			{
				otherNames += getServerName(i, k);
				if (k + 1 < _config.servers[i].server_name.size())
					otherNames += ", ";
			}
			otherNames += ")";
		}
		for (size_t j = 0; j < _config.servers[i].listens.size(); j++)
		{
			std::cout << "Server";
			if (!mainName.empty())
				std::cout << " " << mainName;
			if (!otherNames.empty())
				std::cout << " " << otherNames;
			std::cout << " is running and listening on "
					<< getServerHost(i, j)
					<< ":"
					<< getServerPort(i, j)
					<< std::endl;
		}
	}
}
