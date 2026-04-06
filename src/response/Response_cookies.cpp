#include "webserv.hpp"

// Parse query string and update client cookies accordingly
void Response::updateCookiesFromQuery(const std::string& query)
{
	std::stringstream ss(query);
	std::string pair;

	while (std::getline(ss, pair, '&'))
	{
		size_t eq = pair.find('=');
		if (eq == std::string::npos)
			continue;

		std::string key = pair.substr(0, eq);
		std::string value = pair.substr(eq + 1);

		if (key == "name") // Update name cookie
		{
			_client_name = value;
			_headers.insert(std::make_pair(
				"Set-Cookie", "name=" + value + "; Path=/"
			));
		}
		else if (key == "age") // Update age cookie
		{
			_client_age = value;
			_headers.insert(std::make_pair(
				"Set-Cookie", "age=" + value + "; Path=/"
			));
		}
	}
}

// Update from query string or set defaults if missing
void Response::handleCookies()
{
	std::string query = extractQueryString(findRoot());

	if (!query.empty())
		updateCookiesFromQuery(query);
	else
	{
		std::map<std::string, std::string> clientCookies = _request.getCookies();
	
		// Read existing cookies
		if (clientCookies.find("name") != clientCookies.end())
			_client_name = clientCookies["name"];
	
		if (clientCookies.find("age") != clientCookies.end())
			_client_age = clientCookies["age"];
	
		// Create cookies if they don't exist
		if (clientCookies.find("name") == clientCookies.end())
			_headers.insert(std::make_pair(
				"Set-Cookie", "name=" + _client_name + "; Path=/; HttpOnly"
				));
	
		if (clientCookies.find("age") == clientCookies.end())
			_headers.insert(std::make_pair(
				"Set-Cookie", "age=" + _client_age + "; Path=/; HttpOnly"
			));
	}
}
