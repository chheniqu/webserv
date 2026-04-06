#!/usr/bin/env python3

print("Content-Type: text/html\r\n\r\n")

print("""<!DOCTYPE html>
<html lang="fr">
<head>
	<meta charset="UTF-8">
	<title>Redirecting</title>
	<meta http-equiv="refresh" content="5;url=/">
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
			flex-direction: column;
			gap: 2rem;
			align-items: center;
			justify-content: center;
			text-align: center;
		}

		p {
			font-size: 1.1rem;
			opacity: 0.85;
			animation: glow 1.5s infinite alternate;
		}

		@keyframes glow {
			from {
				text-shadow: 0 0 10px #f87171, 0 0 20px #f87171;
			}
			to {
				text-shadow: 0 0 20px #f87171, 0 0 40px #f87171;
			}
		}
	</style>
</head>
<body>
	<p>Returning to home in 5 seconds…</p>
</body>
</html>
""")
