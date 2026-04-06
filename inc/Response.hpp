#ifndef RESPONSE_HPP
#define RESPONSE_HPP
# include <map>
# include <string>

# include "Request.hpp"
# include "ServerConfig.hpp"
# include "LocationConfig.hpp"
# include "Cgi.hpp"
class Response {
	public:
		Response(const Request& request, const ServerConfig& server, std::multimap<std::string, std::string> headers, std::string body);
		~Response();
		std::string buildResponse();
		void buildStatusText();
		void handleGET();
		void handlePOST();
		void handleDELETE();
		void makeError(int statusCode);
		void executeCGI(const LocationConfig& location, const std::string scriptPath);
	private:
		const Request&		_request;
		const ServerConfig&	_server;
		int					_statusCode;
		std::string			_statusText;
		std::string			_body;
		std::string			_rawResponse;
		std::string			_path;
		std::string			_client_age;
		std::string			_client_name;
		std::vector<std::string> _setCookies;
		
		std::multimap<std::string, std::string> _headers;

		bool					isAutoIndex();
		bool					isMethodAllowed(const LocationConfig* loc, const std::string& method);
		bool					isRedirection();
		bool					checkAccess(const std::string& path);
		bool					_hasError;
		bool					isCGI(const Request& request, const LocationConfig& location);
		std::string				findIndex(std::string path);
		std::string				normalizePath(std::string path);
		std::string				findRoot();
		std::string				buildStatusLine();
		std::string				handleDirectory(const std::string &path);
		std::string				getAutoIndexCSS();
		void					checkLocation();
		void					buildAutoIndexPage(const std::string& path);
		void					executeParent(CGI &cgi, pid_t pid);
		void					makeErrorPage(int statusCode, std::string& fileContent);
		void					setCookies(const std::string& cookie);
		void					handleCookies();
		void					updateCookiesFromQuery(const std::string& query);
		const LocationConfig*	findLocation();
		std::string				findFullPath();

		std::vector<std::string>	listDirectory(std::string path);

};

#endif