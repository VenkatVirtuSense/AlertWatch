#!/usr/bin/env bash

# Not for human use.
# Humans should use make-release-2.bash from the newest version of AlertWatch.

# AlertTester and make-release-2 use this to programmatically build
# a VirtuAlert + AlertWatch release tarball that can be used for automatic
# updates.

# This script checks out a version of AlertWatch and make-release-3.bash that
# may be older than ourselves, and builds it, same as how build.bash
# for VirtuAlert works.

# Usage: bash make-release-4.bash 66a77912b 8e1a88f48 v10.9.8 /media/ubuntu/VST_SD/alert-release-whatever

# Unofficial "strict mode" for Bash

#set -x

set -euo pipefail
IFS=$'\n\t'

# Fail if there's any warnings from the linter about this script
shellcheck "$0"

# Set some environment variables for determinism
export LC_ALL="C.UTF-8"

ALERT_WATCH_COMMIT="$1"

# These are just passed through to make-release-3.

VIRTU_ALERT_COMMIT="$2"
VERSION="$3"
WORKING_DIR="$4"

# We can only run one instance of this script at a time because
# this temp dir is always the same

TEMP_DIR="/media/ubuntu/VST_SD/make-release-4-temp-AKRODFR3"

if [ ! -d "/media/ubuntu/VST_SD" ]; then
	TEMP_DIR="$PWD/make-release-4-temp-AKRODFR3"
fi

rm -rf "$TEMP_DIR"
mkdir "$TEMP_DIR"
mkdir "$TEMP_DIR/AlertWatch"

cd "$ALERT_WATCH_REPO"
git archive --format=tar "$ALERT_WATCH_COMMIT" | tar -x -C "$TEMP_DIR/AlertWatch"

cd "$TEMP_DIR/AlertWatch/AlertWatch"
bash make-release-3.bash "$ALERT_WATCH_COMMIT" "$VIRTU_ALERT_COMMIT" "$VERSION" "$WORKING_DIR"

rm -rf "$TEMP_DIR"

echo "The following section goes into release candidate document"
echo "=========================================================="

TAR_GZ_FILE="VirtuAlert-$VERSION.tar.gz"
VIRTUALERT_TAR_GZ="$WORKING_DIR/$TAR_GZ_FILE"
SHA384SUM=$(sha384sum "$VIRTUALERT_TAR_GZ" | awk '{print $1}')
FILE_SIZE=$(wc -c "$VIRTUALERT_TAR_GZ" | awk '{print $1}')
FILE_SIZE_MB=$(bc <<<"scale=1; $FILE_SIZE / 1048576" | awk '{print int($1+0.5)}')

echo "| File name | $TAR_GZ_FILE |"
echo "| sha384sum | $SHA384SUM | " 
echo "| File size | $FILE_SIZE bytes ($FILE_SIZE_MB MB) |"
echo -e "\n"
