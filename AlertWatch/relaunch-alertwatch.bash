#!/usr/bin/env bash

# Usage: bash relaunch-alertwatch.bash

# Restarts AlertWatch once if it disappears from the process list
# AlertWatch uses this as a dead-man's-switch to recover if it crashes

set -euo pipefail
IFS=$'\n\t'

cd "$HOME/VirtuSense/VirtuAlert"

# Why am I sourcing this? I guess it keeps a 2nd bash process from opening

# shellcheck disable=SC1091
source installed-version/AlertWatch/wait-alertwatch-exit.bash

# I don't want to lock the screen like in bootup.bash so I copied the last
# command from bootup.bash into here

export LD_LIBRARY_PATH=installed-version/Alert/

# Check if relaunch-alertwatch exists in the new version
if [ -f "installed-version/AlertWatch/relaunch-alertwatch.bash" ]
then
	screen -dmS AlertWatch bash -c 'LD_LIBRARY_PATH=installed-version/Alert exec installed-version/AlertWatch/AlertWatch --crash-recovery --just-crashed'
else
	# If it doesn't, we might be reverting to an old version that will crash 
	# when it sees the new launch options. So don't pass those.
	screen -dmS AlertWatch bash -c 'LD_LIBRARY_PATH=installed-version/Alert exec installed-version/AlertWatch/AlertWatch'
fi
