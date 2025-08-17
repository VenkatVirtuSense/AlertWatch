#!/usr/bin/env bash
# Usage: 
# ./connect-to-wifi.bash \
# <ssid> \
# <wpa password>

# Run from the VirtuAlert root dir (/home/ubuntu/VirtuSense/VirtuAlert)
# like all other VirtuAlert scripts

set -euo pipefail
IFS=$'\n\t'

exec installed-version/AlertWatch/AlertWatch connect-to-wifi "$1" "$2" "$3"
