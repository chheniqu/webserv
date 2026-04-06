#include "Cgi.hpp"

CGI::CGI() : _scriptPath(""), _interpreter("")
{
	_stdinPipe[0] = -1;
	_stdinPipe[1] = -1;
	_stdoutPipe[0] = -1;
	_stdoutPipe[1] = -1;
}

void	CGI::buildEnv(const Request &request, const ServerConfig &server, const std::string& scriptFilename)
{
	_env.clear();

	_env.push_back("REQUEST_METHOD=" + request.getMethod());
	//URL path
	_env.push_back("SCRIPT_NAME=" + request.getScriptPath());
	_env.push_back("QUERY_STRING=" + request.getQueryString());
	//how many octets to read from stdin
	std::stringstream	contentLengthSs;
	contentLengthSs << request.getContentLength();
	_env.push_back("CONTENT_LENGTH=" + contentLengthSs.str());
	//create iterator to search in a multimap
	std::multimap<std::string, std::string>::const_iterator it = request.getHeaders().find("content-type");
	//iterator points to valid element if not end()
	if (it != request.getHeaders().end())
		//it->second give the value of the content type header
		_env.push_back("CONTENT_TYPE=" + it->second);
	else
		//set the header to empty if header not present
		_env.push_back("CONTENT_TYPE=");
	//file path
	_env.push_back("SCRIPT_FILENAME=" + scriptFilename);
	std::string	serverName;
	std::multimap<std::string, std::string>::const_iterator iterator = request.getHeaders().find("host");
	if (iterator!= request.getHeaders().end())
	{
		serverName = iterator->second;
		_env.push_back("SERVER_NAME=" + serverName);
	}
	else if (!server.server_name.empty())
		_env.push_back("SERVER_NAME=" + server.server_name[0]);
	else
		_env.push_back("SERVER_NAME=");
	std::stringstream	portSs;
	portSs << server.port;
	_env.push_back("SERVER_PORT=" + portSs.str());
	//add cookies
	std::multimap<std::string, std::string>::const_iterator cookieIt = request.getHeaders().find("cookie");
	if (cookieIt != request.getHeaders().end())
		_env.push_back("HTTP_COOKIE=" + cookieIt->second);
	else
		_env.push_back("HTTP_COOKIE=");
}

char**	CGI::getEnvp()
{
	_envp.clear();

	for (size_t i = 0; i < _env.size(); i++)
		_envp.push_back(const_cast<char*>(_env[i].c_str()));
	_envp.push_back(NULL);
	return &_envp[0];
}

void	CGI::buildArgv(const LocationConfig &location, const std::string &scriptPath)
{
	_argv.clear();
	_scriptPath = scriptPath;
	_interpreter = location.cgi_path;

	if (_interpreter.empty())
		_argv.push_back(const_cast<char*>(_scriptPath.c_str()));
	else
	{
		_argv.push_back(const_cast<char*>(_interpreter.c_str()));
		_argv.push_back(const_cast<char*>(_scriptPath.c_str()));
	}
	_argv.push_back(NULL);
}

char**	CGI::getArgv()
{
	if (_argv.empty())
		return NULL;
	return &_argv[0];
}

bool	CGI::createPipes()
{
	if (pipe(_stdinPipe) == -1)
		return false;
	if (pipe(_stdoutPipe) == -1)
	{
		close (_stdinPipe[0]);
		close (_stdinPipe[1]);
		_stdinPipe[0] = -1;
		_stdinPipe[1] = -1;
		return false;
	}
	return true;
}

void	CGI::executeChild()
{
	// Redirect stdin to read data sent by the parent process
	dup2(_stdinPipe[0], STDIN_FILENO);
	// Redirect stdout so the parent process can read the CGI output
	dup2(_stdoutPipe[1], STDOUT_FILENO);
	closeAllPipe();
	execve(_argv[0], getArgv(), getEnvp());
	exit (EXIT_FAILURE);
}

void	CGI::closeAllPipe()
{
	if (_stdinPipe[0] != -1)
	{
		close (_stdinPipe[0]);
		_stdinPipe[0] = -1;
	}
	if (_stdinPipe[1] != -1)
	{
		close (_stdinPipe[1]);
		_stdinPipe[1] = -1;
	}
	if (_stdoutPipe[0] != -1)
	{
		close (_stdoutPipe[0]);
		_stdoutPipe[0] = -1;
	}
	if (_stdoutPipe[1] != -1)
	{
		close (_stdoutPipe[1]);
		_stdoutPipe[1] = -1;
	}
}

CGI::~CGI()
{
	closeAllPipe();
}