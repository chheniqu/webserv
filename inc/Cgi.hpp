#pragma once

# include <vector>
# include <string>
# include "Request.hpp"
# include "ServerConfig.hpp"
# include "LocationConfig.hpp"

class CGI {

	private:
	
		int							_stdinPipe[2];
		int							_stdoutPipe[2];
		std::string					_scriptPath;
		std::string					_interpreter;
		std::vector<std::string>	_env;
		std::vector<char*>			_argv;
		std::vector<char*>			_envp;
		
		void						closeAllPipe();


	public :

		CGI();
		~CGI();

		void	buildEnv(const Request &request, const ServerConfig &server, const std::string& scriptFilename);
		void	buildArgv(const LocationConfig &location, const std::string &scriptPath);
		void	executeChild();
		bool	createPipes();
		char**	getEnvp();
		char**	getArgv();
		int		getStdinRead() const { return _stdinPipe[0]; };
		int		getStdinWrite() const { return _stdinPipe[1]; };
		int		getStdoutRead() const { return _stdoutPipe[0]; };
		int		getStdoutWrite() const { return _stdoutPipe[1]; };
};