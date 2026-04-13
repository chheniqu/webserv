# webserv

## Description

**webserv** is a fully functional HTTP/1.1 server written in C++98, built from scratch without any external libraries.

The server handles concurrent client connections through a non-blocking I/O model driven by a single `poll()` call. It supports static file serving, file uploads, HTTP redirections, directory listing (autoindex), and CGI script execution. The configuration system is inspired by NGINX's `server` block syntax, allowing multiple virtual servers with independent routing rules to be defined in a single config file.

The bundled demo website — **Big Browser is watching you** — showcases all major features: cookie-based sessions, shell and Python CGI scripts, file upload and deletion, access restrictions, and HTTP redirections.

**Bonus features implemented:**
- Cookie and session management
- Multiple CGI types (`.sh` via bash, `.py` via Python 3)

---

## Project structure

```
webserv/
├── bigbrowser.config       # Main configuration file
├── Makefile
├── inc/                    # Header files
│   ├── webserv.hpp
│   ├── GlobalConfig.hpp
│   ├── ServerConfig.hpp
│   ├── LocationConfig.hpp
│   ├── Request.hpp
│   ├── Response.hpp
│   ├── Client.hpp
│   ├── Server.hpp
│   └── Cgi.hpp
├── src/                    # Source files
│   ├── config/
│   ├── request/
│   ├── response/
│   ├── server/
│   ├── cgi/
│   └── webserv/
└── www/                    # Web root
    ├── html/               # Static pages & error pages
    ├── cgi-bin/            # CGI scripts (.sh, .py)
    ├── uploads/            # Upload destination
    ├── save/               # Data saved by CGI
    ├── test_allowed_method/
    └── test_redirect/
```

---

## Instructions

### Requirements

- A C++98-compatible compiler (`c++` with `-Wall -Wextra -Werror -std=c++98`)
- A UNIX-like system (Linux or macOS)
- For CGI: `bash` and `python3` available in `PATH`

### Compilation

```bash
make
```

Available rules: `all`, `clean`, `fclean`, `re`.

### Running the server

```bash
./webserv [configuration file]
```

Example using the provided config:

```bash
./webserv bigbrowser.config
```

Then open `http://127.0.0.1:8080` in your browser.

Stop the server with `Ctrl+C`.

---

## Configuration

The configuration file uses an NGINX-inspired syntax. Here is the `bigbrowser.config` provided with the project:

```nginx
client_max_body_size 10M;

server {
    listen 127.0.0.1:8080;
    server_name bigbrowser;
    index index.html;
    root /www/html;

    error_page 404 www/html/errors/404.html;
    error_page 403 www/html/errors/403.html;
    error_page 405 www/html/errors/405.html;
    error_page 500 www/html/errors/500.html;
    error_page 502 www/html/errors/502.html;
    error_page 504 www/html/errors/504.html;

    location /cgi-bin/ {
        root /www;
        cgi_path /usr/bin/env;
        cgi_extension .sh .py;
    }

    location /data {
        root /www/html/data;
        index indexx.html inddex.html;
        autoindex on;
    }

    location /uploads {
        upload_enabled on;
        upload_path www/uploads/entry.txt;
        autoindex on;
        root /www/uploads;
        allowed_methods GET POST DELETE;
    }

    location /test_allowed {
        allowed_methods POST;
        autoindex on;
        root /www/test;
    }

    location /test_redirect {
        return 307 /redirected.html;
        root /www/test_redirect;
    }

    location /save {
        root /www/save/;
        allowed_methods DELETE;
    }
}
```

### Supported directives

| Directive | Scope | Description |
|---|---|---|
| `listen` | server | `[ip:]port` to listen on |
| `server_name` | server | One or more hostnames |
| `root` | server / location | Filesystem root for requests |
| `index` | server / location | Default file(s) for directory requests |
| `client_max_body_size` | global / server | Max body size (e.g. `10M`, `512K`) |
| `error_page` | global / server | Custom error pages for HTTP codes |
| `allowed_methods` | location | `GET`, `POST`, `DELETE` |
| `autoindex` | location | `on` / `off` — directory listing |
| `upload_enabled` | location | `on` / `off` |
| `upload_path` | location | Path where uploaded content is stored |
| `cgi_extension` | location | Extensions triggering CGI (e.g. `.sh .py`) |
| `cgi_path` | location | Interpreter used to run CGI scripts |
| `return` | location | HTTP redirection (`301`, `302`, `307`, `308`) |

---

## Features overview

| Feature | How to test |
|---|---|
| Static file serving | `GET http://127.0.0.1:8080/` |
| Directory listing | `GET http://127.0.0.1:8080/data/` |
| File upload | POST form at `/post.html` → stored in `www/uploads/entry.txt` |
| File deletion | `DELETE http://127.0.0.1:8080/uploads/entry.txt` |
| HTTP redirection (307) | `GET http://127.0.0.1:8080/test_redirect/` |
| Method restriction | `GET http://127.0.0.1:8080/test_allowed/` → 405 |
| Shell CGI | `GET http://127.0.0.1:8080/cgi-bin/start.sh` |
| Python CGI | `GET http://127.0.0.1:8080/cgi-bin/home_redirect.py` |
| Cookie session | Fill form at `/get_info.html` → cookies set via `set_cookies.sh` |
| CGI timeout (504) | `GET http://127.0.0.1:8080/cgi-bin/timeout.sh` |
| Custom error pages | Request a non-existent path → custom 404 page |

---

## Resources

- [RFC 7230 — HTTP/1.1: Message Syntax and Routing](https://datatracker.ietf.org/doc/html/rfc7230)
- [RFC 7231 — HTTP/1.1: Semantics and Content](https://datatracker.ietf.org/doc/html/rfc7231)
- [RFC 3875 — The Common Gateway Interface (CGI/1.1)](https://datatracker.ietf.org/doc/html/rfc3875)
- [Beej's Guide to Network Programming](https://beej.us/guide/bgnet/)
- [MDN — HTTP](https://developer.mozilla.org/en-US/docs/Web/HTTP)
- [NGINX documentation](https://nginx.org/en/docs/) — used as a behavioural reference
- `man 2 poll`, `man 2 fork`, `man 2 execve`, `man 2 pipe`, `man 2 waitpid`
