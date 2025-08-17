#!/bin/bash

pkill -f "installed-version/AlertWatch/relaunch-alertwatch.bash" || true
pkill -f "installed-version/AlertWatch/AlertWatch" || true
# Reset hardware watchdog timer to prevent power cycle
(echo 'AT+TMR=0' > /dev/vst-watchdog) > /dev/null 2>&1 || true
