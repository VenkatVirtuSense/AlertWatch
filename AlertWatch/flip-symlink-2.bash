#!/usr/bin/env bash
# Usage: bash flip-symlink-2.bash "versions/v2020-09Sep-08-93f3f184"
# Atomically flips the symlink so VirtuAlert will use the given version

# Unofficial "strict mode" for Bash
set -euo pipefail
IFS=$'\n\t'

TARGET_DIR="$1"

# Make sure the target dir has flip-symlink-2.bash in it, which means
# it's probably a valid Alert version dir

FLIP_SCRIPT="$TARGET_DIR/AlertWatch/flip-symlink-2.bash"

if [ -f "$FLIP_SCRIPT" ]
then
	# Good
	true
else
	echo "Cannot find '$FLIP_SCRIPT'. Is the version installed correctly?"
	exit 1
fi

# Flip the version

RANDOM_NAME=$(dd if=/dev/urandom bs=1 count=10 2> /dev/null | base32)
TEMP_NAME=installed-version.new."$RANDOM_NAME"

ln -s "$1" "$TEMP_NAME"
mv -T "$TEMP_NAME" installed-version
