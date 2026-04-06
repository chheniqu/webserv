#!/bin/bash

printf "Content-Type: text/html\r\n"
printf "\r\n"

echo "<h1>Timeout Test (GET version)</h1>"

sleep_time=6
if [[ "$QUERY_STRING" =~ sleep=([0-9]+) ]]; then
    sleep_time=${BASH_REMATCH[1]}
fi

echo "<p>Going to sleep for $sleep_time seconds...</p>"
sleep $sleep_time  # 
echo "<p>Awake after $sleep_time seconds!</p>"

if [ $sleep_time -gt 5 ]; then
    echo "<p> You shouldn't see this if timeout works (sleep $sleep_time > 5s)</p>"
else
    echo "<p> Normal execution (sleep $sleep_time ≤ 5s)</p>"
fi