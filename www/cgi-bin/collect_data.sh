#!/bin/bash

# Get cookie "name"
client_name="Individual"
client_age="Unknown"
# This line checks if $HTTP_COOKIE contains name=… and captures 
# everything after name= up to the next ;, storing it in client_name.
if [[ "$HTTP_COOKIE" =~ name=([^;]+) ]]; then
    client_name="${BASH_REMATCH[1]}"
fi
if [[ "$HTTP_COOKIE" =~ age=([^;]+) ]]; then
    client_age="${BASH_REMATCH[1]}"
fi

# Handling POST request (with cookies data)
if [[ "$REQUEST_METHOD" == "POST" ]]; then
    # Create or overwrite the file with name and age
    echo "Name: $client_name" > ./www/save/data.txt
    echo "Age: $client_age" >> ./www/save/data.txt

# Respond back to the user with a styled page
printf "Content-Type: text/html\r\n\r\n"
cat << EOF
<!DOCTYPE html>
<html lang="fr">
<head>
    <meta charset="UTF-8">
    <title>Collect</title>
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <style>
        * {
            box-sizing: border-box;
            margin: 0;
            padding: 0;
        }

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
            gap: 2.5rem;
            width: 100%;
        }

        h1 {
            font-size: 2rem;
            font-weight: bold;
        }

        p {
            font-size: 1.2rem;
        }

        button {
            padding: 0.6rem 1.2rem;
            border-radius: 6px;
            border: none;  /* Removed the border */
            background: transparent;
            color: #f87171;
            cursor: pointer;
            transition: all 0.2s ease;
        }

        button:hover {
            background: rgba(241, 123, 123, 0.1);
            color: #fff;
        }

    </style>
</head>
<body>
    <div class="container">
        <h1>Success</h1>
        <p>Your information has been successfully saved to ./www/save/data.txt</p>
        <a href="/cgi-bin/start.sh">
            <button>Go Back</button>
        </a>
    </div>
</body>
</html>
EOF
    exit 0
fi

# Header CGI
printf "Content-Type: text/html\r\n\r\n"

# HTML Content
cat <<EOF
<!DOCTYPE html>
<html lang="fr">
<head>
    <meta charset="UTF-8">
    <title>Data collected</title>
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <style>
        * {
            box-sizing: border-box;
            margin: 0;
            padding: 0;
        }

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
            gap: 2.5rem;
            width: 100%;
        }

        h1 {
            font-size: 2rem;
            font-weight: bold;
        }

        h2 {
            font-size: 1.5rem;
        }

        form {
            display: flex;
            flex-direction: column;
            gap: 1.5rem;
            min-width: 260px;
        }

        button {
            padding: 0.6rem 1.2rem;
            border-radius: 6px;
            border: none; /* Removed the border */
            background: transparent;
            color: #f87171;
            cursor: pointer;
            transition: all 0.2s ease;
        }

        button:hover {
            background: rgba(241, 123, 123, 0.1);
            color: #fff;
        }

    </style>
</head>
<body>
    <div class="container">
        <h1>Your data has been collected</h1>
        <form method="POST" action="/cgi-bin/collect_data.sh">
            <button type="submit">Retrieve your information</button>
        </form>
    </div>
</body>
</html>
EOF
