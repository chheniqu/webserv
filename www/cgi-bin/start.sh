#!/bin/bash

# Get cookie "name"
client_name="Individual"
if [[ "$HTTP_COOKIE" =~ name=([^;]+) ]]; then
    client_name="${BASH_REMATCH[1]}"
fi

# Header CGI
printf "Content-Type: text/html\r\n\r\n"

# HTML Content
cat <<EOF
<!DOCTYPE html>
<html lang="fr">
<head>
    <meta charset="UTF-8">
    <title>Start</title>
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <style>
        * { box-sizing: border-box; margin: 0; padding: 0; }
        body {
            height: 100vh;
            background: #000;
            color: #f87171;
            font-family: system-ui, -apple-system, BlinkMacSystemFont, sans-serif;
            display: flex;
            align-items: center;
            justify-content: center;
        }
        .container {
            display: flex;
            flex-direction: column;
            align-items: center;
            gap: 1.5rem;
            width: 100%;
            text-align: center;
        }
        @keyframes glow {
            from { text-shadow: 0 0 10px #f87171; }
            to   { text-shadow: 0 0 25px #f87171; }
        }
        .box {
            border: 1px solid rgba(248,113,113,0.25);
            padding: 1.5rem 2rem;
            border-radius: 10px;
            box-shadow: 0 0 25px rgba(248,113,113,0.15);
            margin-top: -6vh;
        }
        .dirs { display: flex; flex-direction: column; gap: 0.8rem; min-width: 260px; }
        .dirs a { text-align: center; }
        .files { display: flex; gap: 1.2rem; flex-wrap: wrap; justify-content: center; }
        a {
            color: #f87171; text-decoration: none; padding: 0.6rem 1.2rem;
            border: 1px solid rgba(248,113,113,0.15); border-radius: 6px;
            transition: all 0.2s ease;
        }
        a:hover { background: rgba(248,113,113,0.1); color: #fff; }
        .files a { padding: 0; border: none; border-radius: 0; background: none; }
        .files a:hover { background: none; text-shadow: 0 0 12px #f87171; }
        h2 { font-size: 2rem; animation: glow 1.5s infinite alternate; margin-bottom: 4rem; }
    </style>
</head>
<body>
    <div class="container">
        <h2>Hello $client_name</h2>

        <!-- DIRECTORIES -->
        <div class="box">
            <nav class="dirs">
                <a href="/data/">Authorized files</a>
                <a href="/classified/">Classified</a>
                <a href="/test_allowed_method/">Restricted files</a>
                <a href="/test_redirect/">Internal records</a>
				<a href="/uploads/">Entries repository</a> 
            </nav>
        </div>

        <!-- FILES -->
        <nav class="files">
            <a href="/cgi-bin/home_redirect.py">Home</a>
            <a href="/cgi-bin/collect_data.sh">Retrieve information</a>
			<a href="/post.html">Log entry</a>
            <a href="/cgi-bin/timeout.sh">The System Is Watching (But Not Responding)</a> 
        </nav>
    </div>
</body>
</html>
EOF
