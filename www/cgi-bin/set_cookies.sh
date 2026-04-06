#!/bin/bash

# Set default values
name="N/A"
age="N/A"

if [[ "$QUERY_STRING" =~ name=([^&]*) ]]; then
    name="${BASH_REMATCH[1]}"
fi

if [[ "$QUERY_STRING" =~ age=([^&]*) ]]; then
    age="${BASH_REMATCH[1]}"
fi

# URL encoding to avoid issues with spaces or special characters
# Replace % with \x for printf to read it correctly
name=$(printf '%b' "${name//%/\\x}")
age=$(printf '%b' "${age//%/\\x}")

# Set cookies
printf "Set-Cookie: name=%s; Path=/\r\n" "$name"
printf "Set-Cookie: age=%s; Path=/\r\n" "$age"

# Header CGI
printf "Content-Type: text/html\r\n\r\n"

# HTML page
cat <<EOF
<!DOCTYPE html>
<html lang="fr">
<head>
    <meta charset="UTF-8">
    <title>Information saved</title>
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <style>
        * { box-sizing: border-box; margin: 0; padding: 0; }
        body {
            height: 100vh;
            background: #000;
            color: #f87171;
            font-family: system-ui, -apple-system, BlinkMacSystemFont, sans-serif;
            display: flex;
            flex-direction: column;
            gap: 2rem;
            align-items: center;
            justify-content: center;
            text-align: center;
        }
        h1 {
            font-size: 2.5rem;
            font-weight: 700;
            animation: glow 1.5s infinite alternate;
        }
        @keyframes glow {
            from { text-shadow: 0 0 10px #f87171, 0 0 20px #f87171; }
            to { text-shadow: 0 0 20px #f87171, 0 0 40px #f87171; }
        }
        .btn {
            color: #472727;
            text-decoration: none;
            padding: 0.6rem 1.2rem;
            border: 1px solid rgba(248,113,113,0.12);
            border-radius: 6px;
            transition: background 0.18s, color 0.18s, opacity 0.5s ease;
            background: transparent;
            cursor: pointer;
        }
        .btn:hover {
            background: rgba(248,113,113,0.08);
            color: #fff;
        }
    </style>
</head>
<body>
    <h1>Information saved</h1>
    <a href="/cgi-bin/start.sh" class="btn">Start</a>
</body>
</html>
EOF
