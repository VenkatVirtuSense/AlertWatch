#!/usr/bin/env bash

function check_url {
	# --fail flag
	# https://superuser.com/questions/590099/can-i-make-curl-fail-with-an-exitcode-different-than-0-if-the-http-status-code-i
	
	if curl "$1" > /dev/null 2> /dev/null
	then
		echo "Good"
	else
		echo "$1 bad"
	fi
}

check_url "https://notifications.vstalert.com/actions/action"
check_url "https://vstalert-update.com"
check_url "https://dev.vstalert.com"
check_url "https://teamviewer.com"

echo "Checked all known domains"
