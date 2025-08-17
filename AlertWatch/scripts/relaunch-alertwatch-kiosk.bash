#!/usr/bin/env bash

# Not for human use
# AlertWatchKiosk uses this as a dead-man's switch to recover if it crashes
# It's also part of the update cycle

set -eup pipefail
IFS=$'\n\t'

cd "$HOME/VirtuSense/AlertWatchKiosk"

# shellcheck disable=SC1091
source installed-version/AlertWatch/wait-alertwatch-exit.bash

screen -dmS AlertWatchKiosk bash -c 'installed-version/AlertWatch/AlertWatch --crash-recovery --just-crashed'
