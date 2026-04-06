#ifndef WEBSERV_HPP
# define WEBSERV_HPP

# include <iostream>
# include <string>
# include <string>
# include <vector>
# include <map>
# include <fstream>
# include <sstream>
# include <climits>
# include <cstdlib>
# include <algorithm>
# include <unistd.h>
# include <arpa/inet.h>
# include <sys/socket.h>
# include <poll.h> 
# include <signal.h>
# include <sys/stat.h>
# include <dirent.h>
# include <sys/wait.h>
#include <sys/time.h>

# include "GlobalConfig.hpp"
# include "ServerConfig.hpp"
# include "LocationConfig.hpp"
# include "Server.hpp"
# include "Client.hpp"
# include "Request.hpp"
# include "Response.hpp"
# include "Cgi.hpp"

int			safe_stoi(const std::string& s);
long		safe_stol(const std::string& s);
bool		isDirectory(std::string path);
bool		fileExists(const std::string &path);
bool		canWrite(const std::string &path);
void		checkIP(const std::string& line);
void		checkPort(const std::string& line);
void		printVector(const std::vector<std::string> &vec, const std::string &indent = "");
void		printErrorPages(const std::map<int, std::string> &pages, const std::string &indent = "");
std::string	cleanSemiColon(const std::string& line);
std::string	remove_spaces(const std::string& line);
std::string	to_upper(const std::string& line);
std::string stripQuery(const std::string& path);
std::string extractQueryString(const std::string& path);
std::string	getPostSuccessPage(const std::string& message, const std::string& redirectUrl);

#endif