#include "webserv.hpp"

// Check if the request should be handled by a CGI script based on the location's configuration
bool	Response::isCGI(const Request& request, const LocationConfig& location)
{
	if (location.cgi_path.empty())
		return false;

	std::string    path = request.getPath();
	std::string scriptPath = stripQuery(path);
	std::size_t    dot = scriptPath.rfind('.');
	if (dot == std::string::npos)
		return false;
	std::string    str = scriptPath.substr(dot);
	for (size_t i = 0; i < location.cgi_extension.size(); i++)
	{
		std::cout << str << std::endl;
		if (str == location.cgi_extension[i])
			return true;
	}
	makeError(502);
	return false;
}
// Execute a CGI script by setting up environment, arguments, pipes, and forking a child process
void	Response::executeCGI(const LocationConfig& location, const std::string scriptPath)
{
	CGI	cgi;

	// Set CGI environment variables, prepare arguments for execve and create pipes for parent-child communication
	cgi.buildEnv(_request, _server, scriptPath);
	cgi.buildArgv(location, scriptPath);
	if (!cgi.createPipes())
	{
		makeError(500);
		return;
	}
	// Fork a child process to run the CGI
	pid_t	pid = fork();
	if (pid == -1)
	{
		makeError(500);
		return;
	}
	else if (pid == 0)
		cgi.executeChild();
	else
		executeParent(cgi, pid); // Parent process handles communication and output
}

// Send the request body if needed, reads the CGI output with timeout handling, 
// detects errors or crashes, and builds the final HTTP response from the CGI result.
void	Response::executeParent(CGI &cgi, pid_t pid)
{	
	// Close unused pipe ends in the parent process
	close(cgi.getStdinRead());
	close(cgi.getStdoutWrite());
	
	// Send request body to the CGI for POST requests only
	if (_request.getMethod() == "POST")
	{
		// Reject incomplete request bodies
		if (!_request.isBodyComplete())
		{
			kill(pid, SIGKILL);
			waitpid(pid, NULL, 0);
			makeError(400);
			return;
		}
		std::string body = _request.getBody();
		// Write the request body to the CGI stdin with timeout handling
		if (!body.empty())
		{
			struct pollfd	pfdWrite = {cgi.getStdinWrite(), POLLOUT, 0};
			int				pollResult = poll(&pfdWrite, 1, 2000);
			//FD is ready for writing
			if (pollResult > 0 && (pfdWrite.revents & POLLOUT)) {
        		const char* data = body.c_str();
        		size_t remaining = body.size();
        		ssize_t writtenTotal = 0;
        		while (remaining > 0) {
            		ssize_t written = write(cgi.getStdinWrite(), data + writtenTotal, remaining);
            		if (written == -1) {
                		// Error: write failed
                		if (errno == EINTR) {
                    		// Interrupted by signal, retry
                    		continue;
                		} else {
                    		// Fatal error
                    		std::cerr << "DEBUG CGI: write failed, errno = " << errno << std::endl;
                    		if (pid > 0) {
                        		if (kill(pid, SIGKILL) == -1)
                            		std::cerr << "DEBUG CGI: kill failed, errno = " << errno << std::endl;
                        		waitpid(pid, NULL, 0);
                    		}
                    		makeError(500);
                    		return;
                		}
            			} else if (written == 0) {
                		// No bytes written (unlikely for regular files, but possible for special files)
                		std::cerr << "DEBUG CGI: write returned 0, no progress" << std::endl;
                		if (pid > 0) {
                    		if (kill(pid, SIGKILL) == -1)
                        		std::cerr << "DEBUG CGI: kill failed, errno = " << errno << std::endl;
                    		waitpid(pid, NULL, 0);
                		}
                		makeError(500);
                		return;
            		} else {
                		// Success: update counters
                		writtenTotal += written;
                		remaining -= written;
            		}
        		}
    		}
		}
	}
	
	// Close CGI stdin to signal end of input
	close(cgi.getStdinWrite());

	// Read CGI output with a global timeout
	std::string	cgiOutput;
	char		buffer[4096];
	ssize_t		bytes;

	int			readCount = 0;
	struct timeval start;
	gettimeofday(&start, NULL);

	while (true)
	{
		struct timeval now;
		gettimeofday(&now, NULL);

		long elapsed_ms =
		(now.tv_sec - start.tv_sec) * 1000 +
		(now.tv_usec - start.tv_usec) / 1000;
		// Kill the CGI if it exceeds the execution time limit
		if (elapsed_ms > 100)
		{
			kill(pid, SIGKILL);
			waitpid(pid, NULL, 0);
			close(cgi.getStdoutRead());
			makeError(504);
			return;
		}
		
		long remaining = 100 - elapsed_ms;
		if (remaining < 0)
    		remaining = 0;
		struct pollfd	pfd = {cgi.getStdoutRead(), POLLIN, 0};
		
		// Poll with the remaining time before the global CGI timeout
		int pollResult = poll(&pfd, 1, remaining);
		
		if (pollResult > 0 && (pfd.revents & POLLIN))
		{
			readCount++;
			bytes = read(cgi.getStdoutRead(), buffer, sizeof(buffer));			
			if (bytes > 0)
			{
				cgiOutput.append(buffer, bytes);
			}
			//EOF
			else if (bytes == 0)
			{
				break;
			}
			else // bytes < 0
			{
				break;
			}
		}
		else if (pollResult == 0)
		{
		// Check if the child process is still running without blocking
			int childStatus;
			pid_t result = waitpid(pid, &childStatus, WNOHANG);
			if (result == pid)
				continue;
		}
		else
		{
			break;
		}
	}
	// Wait for the CGI process to terminate and check its exit status
	close(cgi.getStdoutRead());
	
	int	status;
	if (waitpid(pid, &status, 0) == -1)
	{
		makeError(500);
		return;
	}	
	// Check if the CGI process exited successfully, handle errors otherwise
	if (!WIFEXITED(status) || WEXITSTATUS(status) != 0)
	{
		makeError(502);
		return;
	}
	
	// Parse CGI headers and build the HTTP response
	size_t	headerEnd = cgiOutput.find("\r\n\r\n");
	_statusCode = 200;
	
	_headers.clear();
	if (headerEnd == std::string::npos)
	{
		headerEnd = cgiOutput.find("\n\n");
	}
	if (headerEnd != std::string::npos)
	{
		std::string			cgiHeader = cgiOutput.substr(0, headerEnd);
		std::string			cgiBody = cgiOutput.substr(headerEnd + 4);
		
		std::string contentType = "text/html";

		std::istringstream	streamLine(cgiHeader);
		std::string			line;
		int lineNum = 0;
		while (std::getline(streamLine, line))
		{
			lineNum++;
			// Remove trailing '\r'
			if (!line.empty() && line[line.size() - 1] == '\r')
				line.erase(line.size() - 1);	
			//Check if line starts with 'Status: '
			if (line.find("Status: ") == 0)
				_statusCode = std::atoi(line.substr(8).c_str());
			else if (line.find("Content-Type: ") == 0)
				contentType = line.substr(14);
			else if (line.find("Set-Cookie: ") == 0)
				_headers.insert(std::make_pair("Set-Cookie", line.substr(12)));
		}

		_body = cgiBody;
		std::stringstream ss;
		ss << _body.size();
		_headers.insert(std::make_pair("Content-Type", contentType));
		_headers.insert(std::make_pair("Content-Length",  ss.str()));
	}
	// CGI output without header
	else
	{
		_body = cgiOutput;
		std::stringstream ss;
		ss << _body.size();
		_headers.insert(std::make_pair("Content-Type", "text/html"));
		_headers.insert(std::make_pair("Content-Length",  ss.str()));
	}
	
	_headers.insert(std::make_pair("Connection", "close"));
}