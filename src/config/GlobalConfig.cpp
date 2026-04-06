#include "webserv.hpp"

GlobalConfig::GlobalConfig() : client_max_body_size(1024 * 1024), _current_server(NULL), _current_location(NULL), _is_server(false), _has_server(false), _brace_depth(0) {}

// Check and execute a global directive based on the first token in the line
// Throw an error if the directive is unknown
void	GlobalConfig::checkGlobal(const std::string& line)
{
	std::istringstream	iss(line);
	std::string 		first;

	if (_has_server)
		throw std::runtime_error("no Global directive allowed after a Server block");
		
	createMapGlobal();

	// Extract the first token (directive name)
	if (!(iss >> first))
		return ;
	// If the directive is unknown, call throw an exception
	if (_global_check.find(first) == _global_check.end())
		throw std::runtime_error("unknown directive");

	// Get the list of member function pointers associated with the directive
	// then call each function with the line as argument.
	std::vector<void(GlobalConfig::*)(const std::string&)>& func = _global_check[first];
	for (size_t i = 0; i < func.size(); i++)
		(this->*func[i])(line);

}

void	GlobalConfig::checkServer(const std::string& line)
{
	std::istringstream	iss(line);
	std::string 		first;

	createMapServer();

	if (!(iss >> first))
		return ;

	if (_server_check.find(first) == _server_check.end())
		throw std::runtime_error("unknown directive");
	std::vector<void(GlobalConfig::*)(const std::string&)>& func = _server_check[first];
	for (size_t i = 0; i < func.size(); i++)
		(this->*func[i])(line);
}

void	GlobalConfig::checkLocation(const std::string& line)
{
	std::istringstream	iss(line);
	std::string 		first;
	
	createMapLocation();

	if (!(iss >> first))
		return ;
	if (_location_check.find(first) == _location_check.end())
		throw std::runtime_error("unknown directive");
	std::vector<void(GlobalConfig::*)(const std::string&)>& func = _location_check[first];
	for (size_t i = 0; i < func.size(); i++)
		(this->*func[i])(line);
}

// Parse a configuration line according to the current context (GLOBAL, SERVER, LOCATION)
// and call the corresponding handler
void	GlobalConfig::parseDirective(const std::string& line)
{
	// Remove the semicolon at the end to simplify further parsing
	if (!checkSemiColon(line))
		throw std::runtime_error("Syntax error: a semicolon is expected in line: \"" + remove_spaces(line) + "\"");
	std::string clean_line = cleanSemiColon(line);

	// Get the current context from the stack (GLOBAL, SERVER, LOCATION)
	Context temp = context.top();
	switch (temp)
	{
	case GLOBAL:
		try 
		{checkGlobal(clean_line);}
		catch (const std::exception& e){
			throw std::runtime_error("Invalid input for Global context: " + std::string(e.what()) + " in line \"" + remove_spaces(line) + "\"");
		}
		break;
	case SERVER:
		try { checkServer(clean_line);}
		catch (const std::exception& e) {
			throw std::runtime_error("Invalid input for Server context: " + std::string(e.what()) + " in line \"" + remove_spaces(line) + "\"");
		}
		break;
	case LOCATION:
		try { checkLocation(clean_line);}
		catch (const std::exception& e) {
			throw std::runtime_error("Invalid input for Location context: " + std::string(e.what()) + " in line \"" + remove_spaces(line) + "\"");
		}
		break;
	default:
		throw std::runtime_error("Syntax error: unknown directive in line: \"" + remove_spaces(line) + "\"");
	}
}

// Update context stack for each line or dispatch directives to parseDirective
void	GlobalConfig::processLine(const std::string& line)
{
	std::istringstream iss(line);
	std::string first_token;
	iss >> first_token;
	if (isBracket(line, '{'))
	{
		_brace_depth++;
		return;
	}
	if (isBracket(line, '}'))
	{
		// Cannot close a block at the global level; unmatched closing brace
		if (context.size() == 1)
			throw std::runtime_error("Syntax error: unmatched \'}\'");
		else
		{
			Context popped = context.top();
			context.pop();
			_brace_depth--;
			if (popped == SERVER)
			{
				_is_server = false;
				_current_server = NULL;
			}
		}
		return;
	}
	// Check if the line starts a server block
	if (context.top() == GLOBAL && isServer(line))
	{
		// Create a new server and set it as the current server being built
		servers.push_back(ServerConfig());
		_current_server = &servers.back();
		_is_server = true;
		if (!_has_server)
			_has_server = true;
		context.push(SERVER);
		return;
	}
	// Check if the line starts a location block
	if (first_token == "location")
	{
		isLocation(line);
		context.push(LOCATION);
		return;
	}
	// If none of the above, it must be a directive for the current context
	parseDirective(line);
}

void	GlobalConfig::parseConfig(std::ifstream& file)
{
	context.push(GLOBAL);
	std::string line;
	while (std::getline(file, line))
	{
		// Remove comments from the line
		size_t pos = line.find('#');
		if (pos != std::string::npos)
			line = line.substr(0, pos);
		if (line.empty())
			continue;
		processLine(remove_spaces(line));
	}
	if (!_has_server)
		throw std::runtime_error("Error: configuration must include at least one server block");
	if (context.size() > 1)
		throw std::runtime_error("Syntax error: unmatched '}'");
	if (_brace_depth > 0)
		throw std::runtime_error("Syntax error: unmatched '}'");
	for (size_t i = 0; i < servers.size(); i++)
		servers[i].applyDefaults(*this);
	checkServerDuplicates();
}

GlobalConfig::~GlobalConfig() {}
