#include "webserv.hpp"

Response::Response(const Request& request, const ServerConfig& server, std::multimap<std::string, std::string> headers, std::string body)
: _request(request), _server(server), _headers(headers), _body(body), _statusCode(200), _hasError(false), _client_age("N/A"), _client_name("Individual") {};

Response::~Response() {}

// Set the response body and headers and build the HTTP response string
void	Response::makeErrorPage(int statusCode, std::string& fileContent)
{
	_statusCode = statusCode;
	_body = fileContent;
	_headers.clear();

	std::stringstream ss;
	ss << _body.size();

	_headers.insert(std::make_pair("Content-Length", ss.str()));
	_headers.insert(std::make_pair("Content-Type", "text/html"));
	_headers.insert(std::make_pair("Connection", "close"));
}

void Response::makeError(int statusCode) {
	_hasError = true;
	_statusCode = statusCode;
	std::string statusText;
	// Determine default status text based on the HTTP status code
	switch (statusCode)
	{
		case 400: statusText = "Bad Request"; break;
		case 403: statusText = "Forbidden"; break;
		case 404: statusText = "Not Found"; break;
		case 405: statusText = "Method Not Allowed"; break;
		case 413: statusText = "Payload Too Large"; break;
		case 500: statusText = "Internal Server Error"; break;
		case 501: statusText = "Not Implemented"; break;
		case 502: statusText = "Bad Gateway"; break;
		case 504: statusText = "Gateway Timeout"; break;
		default: statusText = "Error"; break;
	}

	std::string errorFilePath = "";
	std::string fileContent;
	// Look for a custom error page in the server configuration
	std::map<int, std::string>::const_iterator it = _server.error_pages.find(statusCode);
	if (it != _server.error_pages.end())
		errorFilePath = it->second;
	// If a custom page exists, read its content
	if (!errorFilePath.empty())
	{
		std::ifstream file(errorFilePath.c_str());
		if (file.is_open()) {
			fileContent.assign((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
		}
	}
	// If no custom page or file is empty, generate a default HTML error page
	if (errorFilePath.empty() || fileContent.empty())
	{
		std::ostringstream oss;
		oss << statusCode;
		fileContent = "<html><body><h1>" + oss.str() + " " + statusText + "</h1></body></html>";
	}
	makeErrorPage(statusCode, fileContent);
}

std::string Response::getAutoIndexCSS()
{
	std::stringstream ss;
	ss << "<style>\n";
	ss << "* { box-sizing: border-box; margin: 0; padding: 0; }\n";
	ss << "body { background: #000; color: #f87171; font-family: system-ui, -apple-system, BlinkMacSystemFont, sans-serif; display: flex; flex-direction: column; align-items: center; justify-content: flex-start; padding: 2rem; height: 100vh; }\n";
	ss << "h1 { font-size: 1.5rem; margin-bottom: 1.5rem; }\n"; // titre non centré
	ss << "ul { list-style: none; padding: 0; display: flex; flex-direction: column; gap: 0.5rem; width: 100%; max-width: 600px; }\n";
	ss << "li a { color: #f87171; text-decoration: none; padding: 0.4rem 0.6rem; transition: all 0.2s; display: block; border-radius: 4px; }\n";
	ss << "li a:hover { background: rgba(248,113,113,0.1); color: #fff; }\n";
	ss << "hr { border: 0; height: 1px; background: rgba(248,113,113,0.2); margin-top: 2rem; width: 100%; max-width: 600px; }\n";
	ss << "</style>\n";
	return ss.str();
}


void	Response::buildAutoIndexPage(const std::string& path)
{
	std::vector<std::string> entries = listDirectory(path);
	std::stringstream ss;

	ss << "<!DOCTYPE html>\n";
	ss << "<html>\n<head>\n";
	ss << "<meta charset=\"UTF-8\">\n";
	ss << "<title>Index of " << _request.getPath() << "</title>\n";
	ss << getAutoIndexCSS();
	ss << "</head>\n<body>\n";
	ss << "<h1>Index of " << _request.getPath() << "</h1>\n";
	

	// Ensure the request path ends with / and generate correct clickable links for each directory entry
	std::string base = _request.getPath();
	if (!base.empty() && base[base.size() - 1] != '/')
		base += "/";
	ss << "<ul>\n";
	for (size_t i = 0; i < entries.size(); ++i)
		ss << "<li><a href=\"" << base + entries[i] << "\">" << entries[i] << "</a></li>\n";
	ss << "</ul>\n";
	ss << "<hr>\n</body>\n</html>\n";
	std::string htmlContent = ss.str();
	std::stringstream len;
	len << htmlContent.size();

	// Fill body and headers so buildResponse() composes the final raw response
	_body = htmlContent;
	_headers.clear();
	_headers.insert(std::make_pair("Content-Type", "text/html"));
	_headers.insert(std::make_pair("Content-Length", len.str()));
	_headers.insert(std::make_pair("Connection", "close"));
}

std::string	Response::handleDirectory(const std::string &path)
{
	const LocationConfig* loc = findLocation();

	// Check if the directory does not belong to a location and is not the root directory → return 403 Forbidden
	if (!loc && _request.getPath() != "/")
	{
		makeError(403);
		return "";
	}
	
	// If the path doesn't end with '/', redirect to path + '/' (301 Moved Permanently)
	if (!_request.getPath().empty() && _request.getPath()[_request.getPath().size() - 1] != '/')
	{
		_statusCode = 302;
		_rawResponse = buildStatusLine();
		_rawResponse += "Location: " + _request.getPath() + "/\r\n\r\n";
		return ("");
	}

	// Try to find an index file in the directory. If autoindex is enabled, generate listing page. Otherwise, return 403 Forbidden
	std::string	index_path = findIndex(path);
	if (!index_path.empty())
		return (index_path);
	if (isAutoIndex() && !loc->root.empty())
	{
		buildAutoIndexPage(path);
		return "";
	}
	else
	{
		makeError(403);
		return "";
	}
}

bool Response::checkAccess(const std::string& path)
{
	struct stat st;
	
	if (stat(path.c_str(), &st) != 0)
	{
		makeError(404);
		return (false);
	}
	if (S_ISDIR(st.st_mode))
	{
		if (access(path.c_str(), R_OK | X_OK) != 0)
		{
			makeError(403);
			return (false);
		}
	}
	else
	{
		if (access(path.c_str(), R_OK) != 0)
		{
			makeError(403);
			return (false);
		}
	}
	return (true);
}

void Response::handleGET()
{
	// Security check
	if (_path.find("..") != std::string::npos || _path.find('\0') != std::string::npos)
	{
		makeError(403);
		return ;
	}
	if (!checkAccess(_path))
		return ;
	
	// Handle directories: check for index files, autoindex, and slash redirections
	if (isDirectory(_path))
	{
		std::string dir_path = handleDirectory(_path);
		if (dir_path.empty())
			return ;
		_path = dir_path;
	}

	// Try to open and read the requested file in binary mode
	std::ifstream	fileToSend(_path.c_str(), std::ios::in | std::ios::binary);
	if (!fileToSend.is_open())
	{
		makeError(404);
		return ;
	}

	// Read full filetoSend and store it in _body
	_body.assign((std::istreambuf_iterator<char>(fileToSend)), std::istreambuf_iterator<char>());
	// Determine Content-Type based on file extension (unknown type by default)
	std::string	contentType = "application/octet-stream";
	if (_path.find(".html") != std::string::npos)
		contentType = "text/html";
	else if (_path.find(".css") != std::string::npos)
		contentType = "text/css";
	else if (_path.find(".js") != std::string::npos)
		contentType = "application/javascript";
	else if (_path.find(".png") != std::string::npos)
		contentType = "image/png";
	else if (_path.find(".jpg") != std::string::npos || _path.find(".jpeg") != std::string::npos)
		contentType = "image/jpeg";
	
	// Fill headers
	std::stringstream ss;
	ss << _body.size();
	_headers.clear();
	_headers.insert(std::make_pair("Content-Type", contentType));
	_headers.insert(std::make_pair("Content-Length", ss.str()));
	_headers.insert(std::make_pair("Connection", "close"));
};

void Response::handleDELETE() {

	struct stat st;
	if (stat(_path.c_str(), &st) != 0) {
		makeError(404);
		return;
	}

	if (S_ISDIR(st.st_mode)) {
		makeError(403);
		return;
	}

	if (unlink(_path.c_str()) != 0) {
		makeError(403);
		return;
	}

	_statusCode = 204;
	_body.clear();

	_headers.clear();
	_headers.insert(std::make_pair("Connection", "close"));
}

void Response::handlePOST() {
	const LocationConfig* loc = findLocation();
	if (!loc || !loc->upload_enabled) {
		makeError(403);
		return;
	}
	std::string path = loc->upload_path;
	const std::string &body = _request.getBody();
	// Check body size against server limit
	if (_request.getBody().size() > _server.client_max_body_size)
	{
		makeError(413);
		return;
	}
	// Security check
	if (fileExists(path) && isDirectory(path)) {
		makeError(403);
		return;
	}
	bool fileExistedBefore = fileExists(path);
	std::ofstream ofs(path.c_str(), std::ios::binary | std::ios::trunc);
	if (!ofs.is_open()) {
		makeError(500);
		return;
	}
	ofs.write(body.c_str(), body.size());
	ofs.close();
	if (ofs.fail()) {
		makeError(500);
		return;
	}
	if (fileExistedBefore) 
		_statusCode = 200;	// 200 OK if file existed
	else
		_statusCode = 201;	// 201 Created if new file
	_body.clear();
	_body = getPostSuccessPage("Your entry has been successfully logged", "/cgi-bin/start.sh");
	std::stringstream ss;
	ss << _body.size();
	_headers.clear();
	_headers.insert(std::make_pair("Content-Length", ss.str()));
	_headers.insert(std::make_pair("Content-Type", "text/html"));
	_headers.insert(std::make_pair("Connection", "close"));
};

// Build the complete HTTP response for the current request:
std::string Response::buildResponse()
{
	bool					CGI = false;
	const LocationConfig*	loc = findLocation();
	std::string				method = _request.getMethod();
	_path = stripQuery(findRoot());

	// Check request method validity, permissions and redirections
	if (method != "GET" && method != "POST" && method != "DELETE")
		makeError(501);
	else if (loc && !isMethodAllowed(loc, method))
		makeError(405);
	if(!_hasError && isRedirection())
		return (_rawResponse);
	
	// Handle CGI execution if needed
	if (loc && isCGI(_request, *loc))
	{
		CGI = true;
		if (method != "GET" && method != "POST")
		{
			makeError(405);
			return _rawResponse;
		}
		std::string	scriptPath = findFullPath();
		size_t	queryPos = scriptPath.find('?');
		if (queryPos != std::string::npos)
			scriptPath = scriptPath.substr(0, queryPos);
		//Verify that the file exist
		if (access(scriptPath.c_str(), F_OK) != 0)
		{
			makeError(404);
			return _rawResponse;
		}
		//Verify that the file is executable
		if (access(scriptPath.c_str(), X_OK) != 0)
		{
			makeError(403);
			return _rawResponse;
		}
		else
			executeCGI(*loc, scriptPath);
	}

	// Call the appropriate handler
	if (!_hasError && CGI == false)
	{
		if (method == "GET")
			handleGET();
		else if (method == "POST")
			handlePOST();
		else if (method == "DELETE")
			handleDELETE();
	}
	// Processe cookies and sets them in the response
	handleCookies();
	
	// Construct the raw HTTP response string including status line, headers, and body
	_rawResponse = buildStatusLine();
	for (std::multimap<std::string, std::string>::const_iterator it = _headers.begin(); it != _headers.end(); ++it)
		_rawResponse += it->first + ": " + it->second + "\r\n";
	_rawResponse += "\r\n" + _body;
	return (_rawResponse);
}