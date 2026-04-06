#include "webserv.hpp"

void	GlobalConfig::storeGlobalClientMaxBodySize(const std::string& line)
{
	std::istringstream	iss(line);
	std::string			keyword;
	std::string			raw_size;
	iss >> keyword >> raw_size;
	size_t		number = atoi(raw_size.c_str());
	char		suffix = raw_size[raw_size.size() - 1];
		if (suffix == 'M' || suffix == 'm')
		number *= 1024 * 1024;
	else if (suffix == 'K' || suffix == 'k')
		number *= 1024;
	client_max_body_size = number;
}

void	GlobalConfig::storeGlobalErrorPage(const std::string& line)
{
	int			                code;
	std::string	                path;
	std::string		    	    keyword;
	std::string					str;
	std::vector<std::string>	tmp;
	std::istringstream	        iss(line);

	iss >> keyword;
	while (iss >> str)
		tmp.push_back(str);
	path = tmp.back();
	for (size_t i = 0; i < tmp.size() - 1; i++)
	{
		code = atoi(tmp[i].c_str());
		default_error_pages[code] = path;
	}
}

void GlobalConfig::storeServerDirectives(const std::string& line)
{
	if (!_current_server)
		return;

	std::istringstream iss(line);
	std::string keyword;
	iss >> keyword;

    if (_server_directives.empty())
    {
		_server_directives["client_max_body_size"] = &ServerConfig::storeClientMaxBodySize;
		_server_directives["error_page"] = &ServerConfig::storeErrorPage;
		_server_directives["index"] = &ServerConfig::storeIndex;
		_server_directives["listen"] = &ServerConfig::storeListen;
		_server_directives["root"] = &ServerConfig::storeRoot;
		_server_directives["server_name"] = &ServerConfig::storeServerName;
	}
		if (_server_directives.find(keyword) != _server_directives.end())
			(_current_server->*_server_directives[keyword])(line);
}

void GlobalConfig::storeLocationDirectives(const std::string& line)
{
	if (!_current_location)
		return;

	std::istringstream iss(line);
	std::string keyword;
	iss >> keyword;

	if (_location_directives.empty())
	{
		_location_directives["autoindex"] = &LocationConfig::storeAutoIndex;
		_location_directives["allowed_methods"] = &LocationConfig::storeAllowedMethods;
		_location_directives["cgi_extension"] = &LocationConfig::storeCgiExtension;
		_location_directives["cgi_path"] = &LocationConfig::storeCgiPath;
		_location_directives["index"] = &LocationConfig::storeIndex;
		_location_directives["upload_enabled"] = &LocationConfig::storeUploadEnabled;
		_location_directives["upload_path"] = &LocationConfig::storeUploadPath;
		_location_directives["return"] = &LocationConfig::storeReturn;
		_location_directives["root"] = &LocationConfig::storeRoot;
	}
	if (_location_directives.find(keyword) != _location_directives.end())
		(_current_location->*_location_directives[keyword])(line);
}