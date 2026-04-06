#include "webserv.hpp"

// Return a pointer to the best matching LocationConfig for the current request URI
const LocationConfig*	Response::findLocation()
{
	std::string				uri = _request.getPath();
	size_t					best_match_len = 0;
	const LocationConfig*	best_loc = NULL;
	
	for (size_t i = 0; i < _server.locations.size(); i++)
	{
		std::string route = _server.locations[i].route_path;
		if (uri.compare(0, route.size(), route) == 0)
		{
			if (route.size() > best_match_len)
			{
				best_match_len = route.size();
				best_loc = &_server.locations[i];
			}
		}
	}
	return (best_loc);
}

// Computes the filesystem path for the request, using the location root if matched
std::string Response::findRoot()
{
	const LocationConfig*	loc = findLocation();
	std::string				path;

	if (loc)
	{
		std::string relativePath = _request.getPath().substr(loc->route_path.size());
		if (relativePath.empty())
			relativePath = "/"; //  fix for URLs that point exactly to the location path
		path = "." + loc->root + normalizePath(relativePath);
	}
	else
		path = "." + _server.root + normalizePath(_request.getPath());
	return (path);
}

std::string Response::findFullPath()
{
	const LocationConfig*	loc = findLocation();
	std::string				path;

	if (loc)
		path = "." + loc->root + normalizePath(_request.getPath());
	else
		path = "." + _server.root + normalizePath(_request.getPath());
	return (path);
}

// Normalize a path by resolving '.', '..' and removing duplicate slashes
std::string	Response::normalizePath(std::string path)
{
	std::vector<std::string> segments;
	std::stringstream ss(path);
	std::string segment;

	while (std::getline(ss, segment, '/'))
	{
		if (segment.empty() || segment == ".")
			continue ;
		if (segment == "..")
		{
			if (!segments.empty())
				segments.pop_back();
		}
		else
			segments.push_back(segment);
	}
	std::string normalizedPath = "/";
	for (size_t i = 0; i < segments.size(); ++i)
	{
		normalizedPath += segments[i];
		if (i != segments.size() - 1)
			normalizedPath += "/";
	}
	return (normalizedPath);
}

std::string	Response::buildStatusLine()
{
	switch (_statusCode)
	{
		case 200: return "HTTP/1.1 200 OK\r\n";
		case 201: return "HTTP/1.1 201 Created\r\n";
		case 204: return "HTTP/1.1 204 No Content\r\n";
		case 301: return "HTTP/1.1 301 Moved Permanently\r\n";
		case 302: return "HTTP/1.1 302 Found\r\n";
		case 307: return "HTTP/1.1 307 Temporary Redirect\r\n";
		case 308: return "HTTP/1.1 308 Permanent Redirect\r\n";
		case 400: return "HTTP/1.1 400 Bad Request\r\n";
		case 403: return "HTTP/1.1 403 Forbidden\r\n";
		case 404: return "HTTP/1.1 404 Not Found\r\n";
		case 405: return "HTTP/1.1 405 Method Not Allowed\r\n";
		case 413: return "HTTP/1.1 413 Payload Too Large\r\n";
		case 500: return "HTTP/1.1 500 Internal Server Error\r\n";
		case 501: return "HTTP/1.1 501 Not Implemented\r\n";
		case 502: return "HTTP/1.1 502 Bad Gateway\r\n";
		case 504: return "HTTP/1.1 504 Gateway Timeout\r\n";
		default:  return "HTTP/1.1 500 Internal Server Error\r\n";
	}
}

bool	Response::isMethodAllowed(const LocationConfig* loc, const std::string& method)
{
	for (std::vector<std::string>::const_iterator it = loc->allowed_methods.begin(); it != loc->allowed_methods.end(); it++)
	{
		if (*it == method)
			return (true);
	}
	return (false);
}

std::string	Response::findIndex(std::string path)
{
	std::vector<std::string> index_list;
	const LocationConfig* loc = findLocation();
	if (loc)
		index_list = loc->index;
	else
		index_list = _server.index;

	if (!path.empty() && path[path.size() - 1] != '/')
		path += "/";
				
	for (size_t i = 0; i < index_list.size(); i++)
	{
		std::string new_path = path + index_list[i];
		std::ifstream	fileToSend(new_path.c_str(), std::ios::in | std::ios::binary);
		if (fileToSend.is_open() && !isDirectory(new_path))
			return (new_path);
	}
	return ("");
}

bool	Response::isAutoIndex()
{
	const LocationConfig* loc = findLocation();
	if (loc)
	{
		if (loc->autoindex == true)
			return (true);
	}
	return (false);
}

std::vector<std::string> Response::listDirectory(std::string path)
{
	std::vector<std::string> entries;
	DIR *dir = opendir(path.c_str());
	if (!dir)
		return (entries);
	struct dirent *entry;
	while ((entry = readdir(dir)) != NULL)
	{
		std::string name = entry->d_name;
		if (name == "."|| name == ".." || name[0] == '.')
			continue ;
		if (isDirectory(path + "/" + name))
			name += "/";
		entries.push_back(name);
	}
	closedir(dir);
	return (entries);
}

bool	Response::isRedirection()
{
	const LocationConfig* loc = findLocation();
	if (loc && loc->has_redirect)
	{
		_statusCode = loc->redirect_code;
		std::string redirect_url = loc->redirect_url;
		if (!redirect_url.empty())
		{
			_rawResponse = buildStatusLine();
			_rawResponse += "Location: " + redirect_url + "\r\n\r\n";
		}
		return (true);
	}
	return (false);
}

void Response::setCookies(const std::string& cookie)
{
	_setCookies.push_back(cookie);
}
