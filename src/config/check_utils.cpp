#include "webserv.hpp"

bool	GlobalConfig::checkSemiColon(const std::string& line)
{
	std::istringstream iss(line);
	std::string token;
	std::string last;

	while(iss >> token)
		last = token;
	if (last.empty())
		return (true);
	if (last == ";")
		return (true);
	if (last[last.size() - 1] == ';')
		return (true);
	return (false);
}

std::string GlobalConfig::cleanSemiColon(const std::string& line)
{
	size_t pos = line.find(';');
	if (pos != std::string::npos)
		return (line.substr(0, pos));
	else
		return (line);
}

void	GlobalConfig::createMapGlobal()
{	
	if (_global_check.empty())
	{
		_global_check["client_max_body_size"].push_back(&GlobalConfig::checkClientMaxBodySize);
		_global_check["client_max_body_size"].push_back(&GlobalConfig::storeGlobalClientMaxBodySize);
		_global_check["error_page"].push_back(&GlobalConfig::checkErrorPage);
		_global_check["error_page"].push_back(&GlobalConfig::storeGlobalErrorPage);
	}
}

void	GlobalConfig::createMapServer()
{	
	if (_server_check.empty())
	{	
		_server_check["client_max_body_size"].push_back(&GlobalConfig::checkClientMaxBodySize);
		_server_check["client_max_body_size"].push_back(&GlobalConfig::storeServerDirectives);

		_server_check["error_page"].push_back(&GlobalConfig::checkErrorPage);
		_server_check["error_page"].push_back(&GlobalConfig::storeServerDirectives);

		_server_check["index"].push_back(&GlobalConfig::checkStringList);
		_server_check["index"].push_back(&GlobalConfig::storeServerDirectives);

		_server_check["listen"].push_back(&GlobalConfig::checkListen);
		_server_check["listen"].push_back(&GlobalConfig::storeServerDirectives);
		
		_server_check["root"].push_back(&GlobalConfig::checkPath);
		_server_check["root"].push_back(&GlobalConfig::storeServerDirectives);

		_server_check["server_name"].push_back(&GlobalConfig::checkStringList);
		_server_check["server_name"].push_back(&GlobalConfig::storeServerDirectives);
	}
}

void	GlobalConfig::createMapLocation()
{	
	if (_location_check.empty())
	{	
		_location_check["autoindex"].push_back(&GlobalConfig::checkBoolean);
		_location_check["autoindex"].push_back(&GlobalConfig::storeLocationDirectives);

		_location_check["allowed_methods"].push_back(&GlobalConfig::checkAllowedMethods);
		_location_check["allowed_methods"].push_back(&GlobalConfig::storeLocationDirectives);

		_location_check["cgi_extension"].push_back(&GlobalConfig::checkCgiExtension);
		_location_check["cgi_extension"].push_back(&GlobalConfig::storeLocationDirectives);

		_location_check["cgi_path"].push_back(&GlobalConfig::checkPath);
		_location_check["cgi_path"].push_back(&GlobalConfig::storeLocationDirectives);

		_location_check["index"].push_back(&GlobalConfig::checkStringList);
		_location_check["index"].push_back(&GlobalConfig::storeLocationDirectives);

		_location_check["upload_enabled"].push_back(&GlobalConfig::checkBoolean);
		_location_check["upload_enabled"].push_back(&GlobalConfig::storeLocationDirectives);

		_location_check["upload_path"].push_back(&GlobalConfig::checkPath);
		_location_check["upload_path"].push_back(&GlobalConfig::storeLocationDirectives);

		_location_check["return"].push_back(&GlobalConfig::checkRedirection);
		_location_check["return"].push_back(&GlobalConfig::storeLocationDirectives);

		_location_check["root"].push_back(&GlobalConfig::checkPath);
		_location_check["root"].push_back(&GlobalConfig::storeLocationDirectives);
	}
}

bool GlobalConfig::isServer(const std::string& line)
{
	std::istringstream	iss(line);
	std::string			token1, token2, token3;

	if (!(iss >> token1))
		return false;
	// token1 starts with "server"
	if (token1.rfind("server", 0) == 0)
	{
		if (token1 == "server")
		{
			// Case 1: "server"
			if (!(iss >> token2))
				return (true);
			// Case 2: "server {"
			if (token2 == "{")
			{
				if (!(iss >> token3))
				{
					_brace_depth++;
					return (true);
				}
				throw std::runtime_error("Syntax error: invalid server declaration in line \"" + remove_spaces(line) + "\"");
			}
			// Anything else starting with "server"
			throw std::runtime_error("Syntax error: invalid server declaration in line \"" + remove_spaces(line) + "\"");
		}
		// Case 3: "server{" 
		if (token1 == "server{")
		{
			if (!(iss >> token2))
			{
				_brace_depth++;
				return (true);
			}
			// Anything after "server{"
			throw std::runtime_error("Syntax error: invalid server declaration in line \"" + remove_spaces(line) + "\"");
		}
		// Anything else starting with "server{"
		throw std::runtime_error("Syntax error: invalid server declaration in line \"" + remove_spaces(line) + "\"");
	}
	return (false);
}

bool GlobalConfig::isLocation(const std::string& line)
{
	if (!_is_server || context.top() != SERVER)
		throw std::runtime_error("Syntax error: Location directive must be inside a Server block");

	std::istringstream	iss(line);
	std::string			token1, token2, token3;

	iss >> token1;
	if (token1 != "location")
		return (false);
	
	if (!(iss >> token2))
		throw std::runtime_error("Syntax error: missing location path");

	std::string route = token2;
	if (!route.empty() && route[route.size() - 1] == '{')
	{
		route.erase(route.size() - 1); // remove '{'
		_brace_depth++;
	}
	// Remove '{' if it exists
	size_t pos = route.find('{');
	if (pos != std::string::npos)
	{
		_brace_depth++;
		route = route.substr(0, pos);
	}
	if (route.empty())
		throw std::runtime_error("Syntax error: location path cannot be empty");
	LocationConfig location;
	location.route_path = route;
	_current_server->locations.push_back(location);
	_current_location = &_current_server->locations.back();
	// Check if there is an open brace
	if (iss >> token3)
	{
		if (token3 == "{")
			_brace_depth++;
		else 
			throw std::runtime_error("Syntax error: incorrect location path in line\"" + remove_spaces(line) + "\"");
	}
	return (true);
}

bool	GlobalConfig::isBracket(const std::string& line, char bracket)
{
	if (line.empty())
		return (false);
	if (line == std::string(1, bracket))
		return (true);
	if (line[0] == bracket)
		throw std::runtime_error("Syntax error: unexpected characters after a bracket in line \"" + line + "\"");
	return (false);
}

void	GlobalConfig::checkIP(const std::string& line)
{
	std::vector<std::string> temp;
	std::istringstream iss(line);
	std::string token;
	while (std::getline(iss, token, '.'))
		temp.push_back(token);
	if (temp.size() != 4)
		throw std::runtime_error("invalid IP address");
	for (size_t i = 0; i < temp.size(); i++)
	{
		int	value = safe_stoi(temp[i]);
		if (value < 0 || value > 255)
			throw std::runtime_error("invalid IP address");
	}
}

void	GlobalConfig::checkPort(const std::string& line)
{
	int	value = safe_stoi(line);
	if (value < 1 || value > 65535)
		throw std::runtime_error("invalid port");
}

bool	GlobalConfig::checkServerNameDuplicates(const std::vector<std::string>& s1, const std::vector<std::string>& s2)
{
	for (size_t i = 0; i < s1.size(); i++)
	{
		for (size_t j = 0; j < s2.size(); j++)
		{
			  if (s1[i] == s2[j])
			  	return  (true);
		}
	}
	return (false);
}

void	GlobalConfig::checkServerDuplicates()
{
	for (size_t i = 0; i < servers.size(); i++)
	{
		for (size_t j = i + 1; j < servers.size(); j++)
		{
			ServerConfig& serv1 = servers[i];
			ServerConfig& serv2 = servers[j];
			if (serv1.host == serv2.host && serv1.port == serv2.port)
			{
				if (checkServerNameDuplicates(serv1.server_name, serv2.server_name))
				{
					std::ostringstream oss;
					oss << "Duplicate server: " << serv1.host << ":" << serv1.port << " with overlapping server_name(s)";
					throw std::runtime_error(oss.str());
				}
			}
		}
	}
}

void	GlobalConfig::print_config()
{
	std::cout << "================ GLOBAL CONFIG ================" << std::endl;
	if (client_max_body_size > 0)
		std::cout << "client_max_body_size = " << client_max_body_size << std::endl;
	if (!default_error_pages.empty())
	{
		std::cout << "default_error_pages :" << std::endl;
		printErrorPages(default_error_pages, "  ");
	}
	std::cout << "\n================ SERVERS ======================" << std::endl;

	for (size_t i = 0; i < servers.size(); i++)
	{
		const ServerConfig &serv = servers[i];
		std::cout << "\n------ SERVER [" << i << "] ";
		if (!serv.server_name.empty())
			std::cout << "(" << serv.server_name[0] << ")";
		std::cout << " ------" << std::endl;
		std::cout << "Listens:" << std::endl;
		for (size_t k = 0; k < serv.listens.size(); k++)
		{
			std::cout << "  " << serv.listens[k].first << ":" << serv.listens[k].second << std::endl;
		}
		if (!serv.server_name.empty())
		{
			std::cout << "server_name :" << std::endl;
			printVector(serv.server_name, "  ");
		}
		if (serv.client_max_body_size > 0)
			std::cout << "client_max_body_size : " << serv.client_max_body_size << std::endl;
		if (!serv.error_pages.empty())
		{
			std::cout << "error_pages :" << std::endl;
			printErrorPages(serv.error_pages, "  ");
		}
		if (!serv.root.empty())
			std::cout << "root : " << serv.root << std::endl;

		if (!serv.index.empty())
		{
			std::cout << "index :" << std::endl;
			printVector(serv.index, "  ");
		}
		if (!serv.locations.empty())
			std::cout << "\n  ---- LOCATIONS ----" << std::endl;
		for (size_t j = 0; j < serv.locations.size(); j++)
		{
			const LocationConfig &loc = serv.locations[j];
			std::cout << "\n  [Location] " << loc.route_path << std::endl;
			if (!loc.root.empty())
				std::cout << "    root = " << loc.root << std::endl;
			if (!loc.index.empty())
			{
				std::cout << "    index :" << std::endl;
				printVector(loc.index, "      ");
			}
			if (!loc.allowed_methods.empty())
			{
				std::cout << "    allowed_methods :" << std::endl;
				printVector(loc.allowed_methods, "      ");
			}
			std::cout << "    autoindex = " << (loc.autoindex ? "on" : "off") << std::endl;
			if (loc.has_redirect)
				std::cout << "    return = " << loc.redirect_code << " " << loc.redirect_url << std::endl;
			std::cout << "    upload_enabled = " << (loc.upload_enabled ? "on" : "off") << std::endl;
			if (!loc.upload_path.empty())
				std::cout << "    upload_path = " << loc.upload_path << std::endl;
			if (!loc.cgi_extension.empty())
			{
				std::cout << "    cgi_extension :" << std::endl;
				printVector(loc.cgi_extension, "      ");
			}
			if (!loc.cgi_path.empty())
				std::cout << "    cgi_path = " << loc.cgi_path << std::endl;
		}
	}
	std::cout << "\n================================================\n";
}
