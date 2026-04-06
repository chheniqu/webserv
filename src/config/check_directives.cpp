#include "webserv.hpp"

void	GlobalConfig::checkClientMaxBodySize(const std::string& line)
{
	std::istringstream	iss(line);
	std::string 		token;
	std::string 		string_value;

	long				value;
	char				unit;

	// Skip the directive key "client_max_body_size"
	iss >> token;
    if (!(iss >> token))
		throw std::runtime_error("missing value");

 	// Extract numeric part and unit from the value and check they are valid
	string_value = token.substr(0, token.size() - 1);
	unit = token[token.size() - 1];
	value = safe_stol(string_value);
	if (unit != 'K' && unit != 'M' && unit != 'G' && unit != 'k' && unit != 'm' && unit != 'g')
		throw std::runtime_error("invalid unit");
}

void	GlobalConfig::checkErrorPage(const std::string& line)
{
	std::istringstream			iss(line);
	std::string 				token;
	std::vector<std::string> 	temp;

	iss >> token;
	
	// Store all remaining tokens (HTTP codes + path) in a vector and proceed to check values
	while(iss >> token)
		temp.push_back(token);
	if (temp.size() == 0 || temp.size() == 1)
		throw std::runtime_error("missing arguments");
	for (size_t i = 0; i < temp.size() - 1; i++)
	{
		int value = safe_stoi(temp[i]);
		if (value < 400 || value > 599)	// ATTENTION A MODIFIER
			throw std::runtime_error("invalid HTTP error code");
	}
}

void	GlobalConfig::checkListen(const std::string& line)
{
	std::istringstream	iss(line);
	std::string 		token;
	int					port;

	iss >> token;

	if (!(iss >> token))
		throw std::runtime_error("missing arguments");
	
	// Check if the token contains a colon, separating IP and port
	size_t pos = token.find(':');
	if (pos != std::string::npos)
	{
		std::string ip = token.substr(0, pos);
		checkIP(ip);
		checkPort(token.substr(pos + 1));
	}
	else
		checkPort(token); // No IP provided, only a port
	
	// Check that there are no extra tokens after IP and port
	if (iss >> token)
		throw std::runtime_error("too many arguments");
}

void	GlobalConfig::checkStringList(const std::string& line)
{
	std::vector<std::string> 	temp;
	std::istringstream	iss(line);
	std::string 		token;

	iss >> token;

	while(iss >> token)
		temp.push_back(token);
	if (temp.size() == 0)
		throw std::runtime_error("missing arguments");
	for (size_t i = 0; i < temp.size(); i++)
	{
		if (temp[i].empty())
			throw std::runtime_error("invalid argument");
	}
}

void	GlobalConfig::checkPath(const std::string& line)
{
	std::istringstream	iss(line);
	std::string 		token;

	iss >> token;

	if (!(iss >> token))
		throw std::runtime_error("missing arguments");
	if (iss >> token)
			throw std::runtime_error("too many arguments");
}

void	GlobalConfig::checkBoolean(const std::string& line)
{
	std::istringstream	iss(line);
	std::string 		token;

	iss >> token;

	if (!(iss >> token))
		throw std::runtime_error("missing arguments");
	if (token != "on" && token != "off")
		throw std::runtime_error("invalid argument");
	if (iss >> token)
		throw std::runtime_error("too many arguments");
}

void	GlobalConfig::checkAllowedMethods(const std::string& line)
{
	std::vector<std::string> methods;
	methods.push_back("GET");
	methods.push_back("POST");
	methods.push_back("DELETE");
	
	std::vector<std::string> 	temp;
	std::istringstream			iss(line);
	std::string 				token;

	iss >> token;
	while(iss >> token)
		temp.push_back(token);
	if (temp.size() == 0)
		throw std::runtime_error("missing arguments");

	for (size_t i = 0; i < temp.size(); i++)
	{
		std::string current_method = to_upper(temp[i]);
		if (std::find(methods.begin(), methods.end(), current_method) == methods.end())
				throw std::runtime_error("invalid method");
	}
}

void	GlobalConfig::checkCgiExtension(const std::string& line)
{
	std::vector<std::string> 	temp;
	std::istringstream		iss(line);
	std::string				token;
	
	iss >> token;
	while(iss >> token)
		temp.push_back(token);
	if (temp.size() == 0)
		throw std::runtime_error("missing arguments");

	for (size_t i = 0; i < temp.size(); i++)
	{
		if (temp[i].empty())
			throw std::runtime_error("missing arguments");
		if (temp[i][0] != '.' || temp[i].size() < 2)
			throw std::runtime_error("invalid extension");
	}
}

void	GlobalConfig::checkRedirection(const std::string& line)
{
	std::istringstream			iss(line);
	std::string 				token;
	std::vector<std::string> 	temp;

	iss >> token;
	
	// Store all remaining tokens (HTTP codes + path) in a vector and proceed to check values
	while(iss >> token)
		temp.push_back(token);
	if (temp.size() != 2)
		throw std::runtime_error("incorrect number of arguments");
	int	code = safe_stoi(temp[0]);
	if (code != 301 && code != 302 && code != 307 && code != 308)
		throw std::runtime_error("invalid HTTP redirection code");
}