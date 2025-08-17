#!/usr/bin/env bash
# Usage: bash wait-alertwatch-exit.bash

# Waits for AlertWatch to not be running, then returns.

# Unofficial "strict mode" for Bash
set -euo pipefail
IFS=$'\n\t'

PROC_NAME="^installed-version/AlertWatch/AlertWatch"

while pkill -0 -f "$PROC_NAME"
do
	sleep 5
done
