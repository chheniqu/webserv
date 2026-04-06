#include "../inc/Request.hpp"

Request::Request() : _headersDone(false), _chunkState(CHUNK_SIZE), _currentChunkSize(0) {}

Request::~Request() {}

bool Request::hasFullHeader() const {
	return _rawString.find("\r\n\r\n") != std::string::npos;
}

bool Request::readRequest(int fd, char* buffer) {
	int bytesRead = read(fd, buffer, 1024);
	if (bytesRead > 0) {
		// Append the newly read data to the raw request string
		_rawString.append(buffer, bytesRead);
	} else if (bytesRead == 0) {
		std::cerr << "Client disconnected." << std::endl;
		return false;
	} else if (bytesRead < 0) {
		std::cerr << "Error reading request from fd: " << fd << std::endl;
		return false;
	}
	return true;
}

bool	Request::parseRequestLine()
{
	// Extract the method
	size_t methodEnd = _rawString.find(' ');
	if (methodEnd == std::string::npos)
		return false;
	_method = _rawString.substr(0, methodEnd);
	// Extract the path
	size_t pathEnd = _rawString.find(' ', methodEnd + 1);
	if (pathEnd == std::string::npos)
		return false;
	_path = _rawString.substr(methodEnd + 1, pathEnd - methodEnd - 1);
	// Extract the HTTP version
	size_t versionEnd = _rawString.find("\r\n", pathEnd + 1);
	if (versionEnd == std::string::npos)
		return false;
	_httpVersion = _rawString.substr(pathEnd + 1, versionEnd - pathEnd - 1);
	return (true);
}

bool	Request::parseHeader()
{
	size_t versionEnd = _rawString.find("\r\n");
	if (versionEnd == std::string::npos)
		return false;
	size_t headerEnd = _rawString.find("\r\n\r\n", versionEnd + 2);
	if (headerEnd == std::string::npos)
		return false;
	// Extracts all header lines into a stringstream and iterates line by line
	std::string headersPart = _rawString.substr(versionEnd + 2, headerEnd - versionEnd - 2);
	std::stringstream ss(headersPart);
	std::string line;
	while (std::getline(ss, line)) {
		if (!line.empty() && line[line.size() - 1] == '\r')
			line.erase(line.size() - 1);
		size_t colonPos = line.find(':');
		if (colonPos != std::string::npos) {
			// Split each header line at the : to separate key and value and clean the value
			std::string key = line.substr(0, colonPos);
			std::string value = line.substr(colonPos + 1);
			while (!value.empty() && value[0] == ' ')
				value.erase(0, 1);
			for (size_t i = 0; i < key.size(); i++)
				key[i] = std::tolower(static_cast<unsigned char>(key[i]));
			_headers.insert(std::make_pair(key,value));
		}
	}
	return (true);
}

// Parsing and storing the request line and headers
bool Request::parseRequest() {
	if (!parseRequestLine())
		return (false);
	if (!parseHeader())
		return (false);
	return true;
}

// Check if the request has a body
bool Request::hasBody() const {
	if (_headers.find("content-length") != _headers.end()) {
		return true;
	}
	if (_headers.find("transfer-encoding") != _headers.end() &&
		_headers.find("transfer-encoding")->second == "chunked") {
		return true;
	}
	return false;
}

// Check if the body is complete based on Content-Length
bool Request::isBodyComplete() const {
	if (_headers.find("content-length") == _headers.end())
		return true;
	size_t cl = getContentLength();
	if (_body.size() < cl)
		return false;
	if (_body.size() > cl)
		return false;
	return true;
}

// Extract the body from the raw request string
void Request::extractBody() {
	size_t headerEnd = _rawString.find("\r\n\r\n");
	if (headerEnd == std::string::npos) {
		return;
	}
	size_t bodyStart = headerEnd + 4;
	if (bodyStart < _rawString.size()) {
		_body = _rawString.substr(bodyStart);
	}
}

// Check for errors in headers (both Content-Length and Transfer-Encoding present/multiple Content-Length)
bool Request::headerConflicts() const {
	bool hasCL = _headers.find("content-length") != _headers.end();
	bool hasTE = _headers.find("transfer-encoding") != _headers.end();
	if (hasCL && hasTE) {
		return true;
	}
	if (_headers.count("content-length") > 1) {
		return true;
	}
	return false;
}

// Determine the body type based on headers (chunked body to be supported later, for CGIs)
BodyType Request::getBodyType() const {
	if (_headers.find("content-length") != _headers.end()) {
		return CONTENT_LENGTH;
	}
	if (_headers.find("transfer-encoding") != _headers.end() &&
		_headers.find("transfer-encoding")->second == "chunked") {
		return CHUNKED;
	}
	return NO_BODY;
}

// Validate that Content-Length is a valid number
bool Request::validContentLength() const {
	std::multimap<std::string, std::string>::const_iterator it = _headers.find("content-length");
	if (it == _headers.end())
		return true;
	const std::string &value = it->second;
	for (size_t i = 0; i < value.size(); i++) {
		if (!std::isdigit((unsigned char)value[i]))
			return false;
	}
	return true;
}

// Merge all validation checks
bool Request::requestValidation() const {
	if (_method.empty() || _path.empty() || _httpVersion.empty())
		return false;
	if (!verifyHostHeader())
		return false;
	if (headerConflicts())
		return false;
	if (!validContentLength())
		return false;
	if (!validateHTTPVersion())
		return false;
	return true;
}

static bool isValidHex(const std::string &s) {
	if (s.empty())
		return false;
	for (size_t i = 0; i < s.size(); ++i) {
		if (!std::isxdigit(static_cast<unsigned char>(s[i])))
			return false;
	}
	return true;
}

bool Request::parseChunkedBody() {
	while (true) {
		// Read the chunk size (in hexadecimal)
		if (_chunkState == CHUNK_SIZE) {
			size_t pos = _body.find("\r\n");
			if (pos == std::string::npos)
				return false; // Chunk size line not fully received yet
			std::string hexSize = _body.substr(0, pos);
			if (!isValidHex(hexSize)) {
				_chunkState = CHUNK_ERROR;
				return false;
			}
			// Convert hex chunk size to decimal
			_currentChunkSize = std::strtol(hexSize.c_str(), NULL, 16);
			_body.erase(0, pos + 2);
			// Chunk size 0 means end of the chunked body
			if (_currentChunkSize == 0) {
				if (_body.substr(0, 2) != "\r\n") {
					_chunkState = CHUNK_ERROR;
					return false;
				}
				_body.erase(0, 2);
				if (!_body.empty()) {
					_chunkState = CHUNK_ERROR;
					return false;
				}
				_chunkState = CHUNK_DONE;
				_body = _decodedBody;
				return true;
			}
			_chunkState = CHUNK_DATA;
		}
		// Read the chunk data
		if (_chunkState == CHUNK_DATA) {
			if (_body.size() < _currentChunkSize + 2)
				return false; // Chunk data not fully received yet
			// Append decoded data and remove chunk + CRLF
			if (_body.substr(_currentChunkSize, 2) != "\r\n") {
				_chunkState = CHUNK_ERROR;
				return false;
			}
			_decodedBody.append(_body.substr(0, _currentChunkSize));
			_body.erase(0, _currentChunkSize + 2);
			_chunkState = CHUNK_SIZE;
		}
		if (_chunkState == CHUNK_DONE)
			return true;
	}
}

// Get the Content-Length value
size_t Request::getContentLength() const {
	std::multimap<std::string, std::string>::const_iterator it =
		_headers.find("content-length");
	if (it == _headers.end())
		return 0;
	return static_cast<size_t>(std::atoi(it->second.c_str()));
}

// Check if the body size exceeds Content-Length
bool Request::bodyTooLarge() const {
	if (_headers.find("content-length") == _headers.end())
		return false;
	return _body.size() > getContentLength();
}

// Parse a Cookie header into key-value pairs.
void Request::parseCookies(const std::string& cookieHeader)
{
	std::istringstream iss(cookieHeader);
	std::string token;

	while (std::getline(iss, token, ';'))
	{
		// Remove spaces
		size_t start = token.find_first_not_of(" \t");
		if (start == std::string::npos)
			continue;
		token = token.substr(start);

		size_t pos = token.find('=');
		if (pos != std::string::npos)
		{
			std::string key = token.substr(0, pos);
			std::string value = token.substr(pos + 1);
			_cookies[key] = value;
		}
	}
}