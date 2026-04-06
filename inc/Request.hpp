#ifndef REQUEST_HPP
#define REQUEST_HPP
#include <iostream>
#include <map>
#include <string>
#include <unistd.h>
#include <cstring>
#include <cstdlib>
#include <sstream>

enum ChunkState {
	CHUNK_SIZE,
	CHUNK_DATA,
	CHUNK_DONE,
	CHUNK_ERROR
};

enum BodyType {
	NO_BODY,
	CONTENT_LENGTH,
	CHUNKED
};

class Request {
	public:
		Request();
		~Request();
		bool readRequest(int fd, char* buffer);
		bool parseRequest();
		bool hasFullHeader() const;
		bool getHeadersDone() const { return _headersDone; };
		bool hasBody() const;
		bool isBodyComplete() const;
		bool verifyHostHeader() const;
		bool headerConflicts() const;
		bool validContentLength() const;
		bool validateHTTPVersion() const;
		bool requestValidation() const;
		bool parseChunkedBody();
		bool isRequestLineComplete() const;
		bool isComplete() const;
		bool bodyTooLarge() const;
		bool parseHeader();
		bool parseRequestLine();
		std::string getMethod() const { return _method; }
		std::string getPath() const { return _path; }
		std::string getHttpVersion() const { return _httpVersion; }
		std::string getQueryString() const { return _queryString; };
		std::string getScriptPath() const { return _scriptPath; };
		std::string getBody() const { return _body; }
		void extractBody();
		void printRequest() const;
		void parseCookies(const std::string& cookieHeader);
		std::map<std::string, std::string> getCookies() const { return _cookies; }
		const std::multimap<std::string, std::string>& getHeaders() const { return _headers; }
		BodyType getBodyType() const;
		size_t getContentLength() const;
	private:
		bool _headersDone;
		std::string _rawString;
		std::string _method;
		std::string _path;
		std::string _httpVersion;
		std::string _body;
		std::string	_queryString;
		std::string	_scriptPath;
		std::multimap<std::string, std::string> _headers;
		size_t _currentChunkSize;
		std::string _decodedBody;
		std::map<std::string, std::string> _cookies;
		ChunkState _chunkState;

};

#endif