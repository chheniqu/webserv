
#ifndef SERVER_CONFIG_HPP
# define SERVER_CONFIG_HPP

# include <string>
# include <vector>
# include <map>

class LocationConfig;
class GlobalConfig;

class ServerConfig
{		
	public:
		int 										port;
		size_t										client_max_body_size;
		std::string 								host;
		std::string									root;
		std::map<int, std::string>					error_pages;
		std::vector<LocationConfig>					locations;
		std::vector<std::string>					server_name;
		std::vector<std::string>					index;
		std::vector< std::pair<std::string, int> >	listens;

		ServerConfig();
		~ServerConfig();

		void	storeListen(const std::string& line);
		void	storeServerName(const std::string& line);
		void	storeClientMaxBodySize(const std::string& line);
		void	storeIndex(const std::string& line);
		void	storeRoot(const std::string& line);
		void	storeErrorPage(const std::string& line);
		void	applyDefaults(const GlobalConfig& global);
};

#endif