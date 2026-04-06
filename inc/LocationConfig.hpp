#ifndef LOCATION_CONFIG_HPP
# define LOCATION_CONFIG_HPP

# include <string>
# include <vector>

class LocationConfig
{
	public:
		bool						autoindex;
		bool						has_redirect;
		bool						upload_enabled;
		int							redirect_code;
		std::string					root;
		std::string					route_path;
		std::string					redirect_url;
		std::string					upload_path;
		std::string					cgi_path;
		std::vector<std::string>	allowed_methods;
		std::vector<std::string>	index;
		std::vector<std::string>	cgi_extension;

		LocationConfig();
		~LocationConfig();

		void	storeRoot(const std::string& line);
		void	storeAutoIndex(const std::string& line);
		void	storeAllowedMethods(const std::string& line);
		void	storeIndex(const std::string& line);
		void	storeUploadEnabled(const std::string& line);
		void	storeUploadPath(const std::string& line);
		void	storeCgiExtension(const std::string& line);
		void	storeCgiPath(const std::string& line);
		void	storeReturn(const std::string& line);
		std::string	getPath() const;
};

#endif