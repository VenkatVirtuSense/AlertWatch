#!/usr/bin/env bash

shellcheck "$0"

export DISPLAY=:0

until RESULT=$({ xscreensaver-command -lock 1> /dev/null; } 2>&1)
do
	echo "$RESULT"
	
	if [ "$RESULT" == "xscreensaver-command: already locked." ]; then
		break
	fi
done

echo "Good!"
