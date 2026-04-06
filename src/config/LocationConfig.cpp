#include "webserv.hpp"

LocationConfig::LocationConfig() : route_path(""), root (""), allowed_methods(), autoindex(false), has_redirect(false), redirect_code(0), redirect_url(""), upload_enabled(false), upload_path(""), cgi_extension(), cgi_path("")
{
	allowed_methods.push_back("GET");
}

void	LocationConfig::storeRoot(const std::string& line)
{
	std::string			path;
	std::string			keyword;
	std::istringstream	iss(line);
	
	iss >> keyword >> path;
	root = path;
}

void	LocationConfig::storeAutoIndex(const std::string& line)
{
	std::istringstream	iss(line);
	std::string			keyword, str;
	iss >> keyword >> str;
	if (str == "on")
		autoindex = true;
}

void	LocationConfig::storeAllowedMethods(const std::string& line)
{
	std::istringstream	iss(line);
	std::string			keyword, token;
	iss >> keyword;
	allowed_methods.clear();
	while (iss >> token)
		allowed_methods.push_back(to_upper(token));
}

void	LocationConfig::storeIndex(const std::string& line)
{
	std::istringstream	iss(line);
	std::string			keyword, str;
	iss >> keyword;
	index.clear();
	while (iss >> str)
		index.push_back(str);
}

void	LocationConfig::storeUploadEnabled(const std::string& line)
{
	std::istringstream iss(line);
	std::string			keyword, isEnabled;
	iss >> keyword >> isEnabled;
	if (isEnabled == "on")
		upload_enabled = true;
}

void	LocationConfig::storeUploadPath(const std::string& line)
{
	std::istringstream	iss(line);
	std::string			keyword, path;
	iss >> keyword >> path;
	upload_path = path;
}

void	LocationConfig::storeCgiExtension(const std::string& line)
{
	std::istringstream	iss(line);
	std::string			keyword, extension;
	iss >> keyword;
	cgi_extension.clear();
	while (iss >> extension)
		cgi_extension.push_back(extension);
}

void	LocationConfig::storeCgiPath(const std::string& line)
{
	std::istringstream	iss(line);
	std::string			keyword, path;
	iss >> keyword >> path;
	cgi_path = path;
}

void	LocationConfig::storeReturn(const std::string& line)
{
	int					code;
	std::istringstream	iss(line);
	std::string			keyword, url;
	iss >> keyword >> code >> url;
	redirect_code = code;
	redirect_url = url;
	has_redirect = true;
}

LocationConfig::~LocationConfig() {}