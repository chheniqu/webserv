#include "webserv.hpp"

void printVector(const std::vector<std::string> &vec, const std::string &indent)
{
	for (size_t i = 0; i < vec.size(); i++)
		std::cout << indent << "- " << vec[i] << std::endl;
}

void printErrorPages(const std::map<int, std::string> &pages, const std::string &indent)
{
	for (std::map<int, std::string>::const_iterator it = pages.begin(); it != pages.end(); ++it)
		std::cout << indent << it->first << " => " << it->second << std::endl;
}

int		safe_stoi(const std::string& s)
{
	errno = 0;
	char*	end;
	long	value = std::strtol(s.c_str(), &end, 10);

	if (*end != '\0')
		throw std::runtime_error("invalid integer");
	if (errno == ERANGE || value < INT_MIN || value > INT_MAX)
		throw std::runtime_error("integer out of range");
	return (static_cast<int>(value));
}

long	safe_stol(const std::string& s)
{
	errno = 0;
	char*	end;
	long	value = std::strtol(s.c_str(), &end, 10);

	if (*end != '\0')
		throw std::runtime_error("invalid integer");
	if (errno == ERANGE || value < LONG_MIN || value > LONG_MAX)
		throw std::runtime_error("integer out of range");
	return (static_cast<long>(value));
}

std::string	to_upper(const std::string& line)
{
	std::string res = line;
	for (size_t i = 0; i < res.size(); i++)
		res[i] = static_cast<unsigned char>(std::toupper(res[i]));
	return (res);
}

std::string	remove_spaces(const std::string& line)
{
	size_t	first = line.find_first_not_of(" \t");
	size_t	last = line.find_last_not_of(" \t");

	if (first == std::string::npos || last == std::string::npos)
		return (std::string());

	if (first == 0 && last == line.size() - 1)
		return (line);

	return (line.substr(first, last - first + 1));
}

bool	isValidHex(const std::string &s) {
	if (s.empty())
		return false;
	for (size_t i = 0; i < s.size(); ++i) {
		if (!std::isxdigit(static_cast<unsigned char>(s[i])))
			return false;
	}
	return true;
}

bool	isDirectory(std::string path)
{
	struct stat	st;

	if (stat(path.c_str(), &st) == 0)
	{
		if (S_ISDIR(st.st_mode))
			return (true);
		else
			return (false);
	}
	return (false);
}

std::string stripQuery(const std::string& path)
{
	size_t pos = path.find('?');
	if (pos == std::string::npos)
		return path;
	return path.substr(0, pos);
}

std::string extractQueryString(const std::string& path)
{
	size_t pos = path.find('?');
	if (pos == std::string::npos)
		return "";
	return path.substr(pos + 1);
}

//POST helper functions
bool fileExists(const std::string &path) {
	struct stat st;
	return stat(path.c_str(), &st) == 0;
}

bool canWrite(const std::string &path) {
	return access(path.c_str(), W_OK) == 0;
}

std::string getPostSuccessPage(const std::string& message,
							const std::string& redirectUrl)
{
	std::stringstream ss;

	ss << "<!DOCTYPE html>\n"
		"<html lang=\"fr\">\n"
		"<head>\n"
		"    <meta charset=\"UTF-8\">\n"
		"    <title>Entry Logged</title>\n"
		"    <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\n"
		"    <style>\n"
		"        * { box-sizing: border-box; margin: 0; padding: 0; }\n"
		"        body {\n"
		"            height: 100vh;\n"
		"            background: #000;\n"
		"            color: #f87171;\n"
		"            font-family: system-ui, -apple-system, BlinkMacSystemFont, sans-serif;\n"
		"            display: flex;\n"
		"            align-items: center;\n"
		"            justify-content: center;\n"
		"        }\n"
		"        .container {\n"
		"            display: flex;\n"
		"            flex-direction: column;\n"
		"            align-items: center;\n"
		"            gap: 2.5rem;\n"
		"            width: 100%;\n"
		"        }\n"
		"        h1 { font-size: 2rem; font-weight: bold; }\n"
		"        button {\n"
		"            padding: 0.6rem 1.2rem;\n"
		"            border-radius: 6px;\n"
		"            border: none;\n"
		"            background: transparent;\n"
		"            color: #f87171;\n"
		"            cursor: pointer;\n"
		"            transition: all 0.2s ease;\n"
		"        }\n"
		"        button:hover { background: rgba(241, 123, 123, 0.1); color: #fff; }\n"
		"        a { text-decoration: none; }\n"
		"    </style>\n"
		"</head>\n"
		"<body>\n"
		"    <div class=\"container\">\n"
		"        <h1>";

	ss << message;

	ss << "</h1>\n"
		"        <a href=\"" << redirectUrl << "\">\n"
		"            <button>Back to Home</button>\n"
		"        </a>\n"
		"    </div>\n"
		"</body>\n"
		"</html>";

	return ss.str();
}
