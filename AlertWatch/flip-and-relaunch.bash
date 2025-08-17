#!/usr/bin/env bash

# Usage: bash flip-and-relaunch.bash v3.0.0

# Atomically flips the symlink so VirtuAlert will use the given version
# This version also waits for the AlertWatch process to exit
# And then just calls bootup.bash

# AlertWatch should call this script as a detached process and then
# exit when it wants to relaunch itself in a different version

# Unofficial "strict mode" for Bash
set -euo pipefail
IFS=$'\n\t'

SCRIPT_DIR=installed-version/AlertWatch

bash $SCRIPT_DIR/flip-symlink-2.bash "versions/$1"
bash $SCRIPT_DIR/bootup.bash
