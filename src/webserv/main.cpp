#include "webserv.hpp"

static	Server *g_server = NULL;

void	signal_handler(int signal) {
	(void)signal;
	if (g_server)
		g_server->stop();
}

int main(int ac, char **av)
{
	try
	{
		if (ac != 2)
			throw std::runtime_error("Incorrect number of arguments");
		std::ifstream file(av[1]);
		if (!file.is_open())
			throw std::runtime_error("Could not open file");
		GlobalConfig config;
		config.parseConfig(file);
		file.close();
		// config.print_config();
		signal(SIGINT, signal_handler);
		Server serv;
		g_server = &serv;
		serv.setConfig(config);
		serv.init();
		serv.run();
	}
	catch(const std::exception& e)
	{
		std::cerr << e.what() << std::endl;
		return (1);
	}
	return (0);
}
