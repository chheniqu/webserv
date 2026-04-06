#ifndef GLOBAL_CONFIG_HPP
# define GLOBAL_CONFIG_HPP

# include <string>
# include <vector>
# include <map>
# include <stack>

enum Context {
	GLOBAL,
	SERVER,
	LOCATION
};

class ServerConfig;
class LocationConfig;

class GlobalConfig
{
	private : 

		std::stack<Context>		context;	
		bool					_is_server;	
		bool					_has_server;
		int						_brace_depth;

		std::map<std::string, std::vector<void(GlobalConfig::*)(const std::string&)> > _global_check;
		std::map<std::string, std::vector<void(GlobalConfig::*)(const std::string&)> > _server_check;
		std::map<std::string, std::vector<void(GlobalConfig::*)(const std::string&)> > _location_check;

		std::map<std::string, void(ServerConfig::*)(const std::string&)>	_server_directives;
		std::map<std::string, void(LocationConfig::*)(const std::string&)>	_location_directives;

		void		createMapGlobal();
		void		createMapServer();
		void		createMapLocation();

		void		checkGlobal(const std::string& line);
		void		checkServer(const std::string& line);
		void		checkLocation(const std::string& line);
		void		checkClientMaxBodySize(const std::string& line);
		void		checkErrorPage(const std::string& line);
		void		checkListen(const std::string& line);
		void		checkStringList(const std::string& line);
		void		checkPath(const std::string& line);
		void		checkBoolean(const std::string& line);
		void		checkAllowedMethods(const std::string& line);
		void		checkCgiExtension(const std::string& line);
		void		checkRedirection(const std::string& line);

		void		storeGlobalClientMaxBodySize(const std::string& line);
		void		storeGlobalErrorPage(const std::string& line);
		void		storeServerDirectives(const std::string& line);
		void		storeLocationDirectives(const std::string& line);

		bool		checkSemiColon(const std::string& line);
		bool		isServer(const std::string& line);
		bool		isLocation(const std::string& line);
		bool		isBracket(const std::string& line, char bracket);
		void		checkIP(const std::string& line);
		void		processLine(const std::string& line);
		void		parseDirective(const std::string& token);
		void		checkPort(const std::string& line);
		void 		checkServerDuplicates();
		bool		checkServerNameDuplicates(const std::vector<std::string>& s1, const std::vector<std::string>& s2);
		std::string	cleanSemiColon(const std::string& line);

	public:

		size_t						client_max_body_size;
		std::map<int, std::string>	default_error_pages;
		std::vector<ServerConfig>	servers;
		ServerConfig*				_current_server;
		LocationConfig*				_current_location;
		
		GlobalConfig();
		~GlobalConfig();

		void	parseConfig(std::ifstream& file);
		void	print_config();
};

#endif