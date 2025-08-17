#!/usr/bin/env bash

# Usage: bash get-release-info.bash VirtuAlert-v1.0.0.tar.gz
# Run on a VirtuAlert tar file to print out interesting info about it.
# This information can be copied or concatenated directly into
# changelog.md when a new production release is made.

# This script creates a temporary file for readelf to use.
# This script does not touch the changelog.
# It takes a few seconds to run because it's not optimized.

set -euo pipefail
IFS=$'\n\t'

shellcheck "$0"

TAR_FILE="$1"
DATE=$(date "+%Y-%m%b-%d %H:%M:%S")
SHA256=$(sha256sum "$TAR_FILE" | cut -b -64)

# https://stackoverflow.com/questions/965053/extract-filename-and-extension-in-bash
# I've never seen this syntax before. Bash is full of surprises.
FILE_NAME_ONLY=${TAR_FILE##*/}

REGEX="versions/([^/]*)/"

if [[ $(tar -tf "$TAR_FILE" | grep "versions/[^/]*/" | head -n 1) =~ $REGEX ]]
then
	VERSION="${BASH_REMATCH[1]}"
else
	echo "Can't get version name"
	exit 1
fi

ALERT_COMMIT_HASH=$(tar -xOf "$TAR_FILE" "versions/$VERSION/Alert/commit.txt")
ALERT_WATCH_COMMIT_HASH=$(tar -xOf "$TAR_FILE" "versions/$VERSION/AlertWatch/commit.txt")
MAKE_RELEASE_HASH=$(tar -xOf "$TAR_FILE" "versions/$VERSION/AlertWatch/make-release-hash.txt" | cut -b -64)

TEMP_FILE=LU7X34WDXRWDE.temp
function get_build_id()
{
	local EXE="$1"
	readelf -n "$EXE" | grep "Build ID:" | cut -b 15-
}

tar -xOf "$TAR_FILE" "versions/$VERSION/Alert/VirtuAlertOrbbec" > "$TEMP_FILE"
ALERT_BUILD_ID=$(get_build_id "$TEMP_FILE")

tar -xOf "$TAR_FILE" "versions/$VERSION/AlertWatch/AlertWatch-binary" > "$TEMP_FILE"
ALERT_WATCH_BUILD_ID=$(get_build_id "$TEMP_FILE")

rm "$TEMP_FILE"

echo "## $VERSION"
echo

echo "$FILE_NAME_ONLY"
echo

echo "Release info generated at local time $DATE"
echo

echo "- SHA256 of tar file: $SHA256"
echo "- VirtuAlert build ID: $ALERT_BUILD_ID"
echo "- AlertWatch build ID: $ALERT_WATCH_BUILD_ID"
echo "- VirtuAlert commit $ALERT_COMMIT_HASH"
echo "- AlertWatch commit $ALERT_WATCH_COMMIT_HASH"
echo "- SHA256 of make-release script used: $MAKE_RELEASE_HASH"
echo ""

echo "Run 'git tag VirtuAlert-$VERSION $ALERT_COMMIT_HASH'"
echo "and 'git tag AlertWatch-$VERSION $ALERT_WATCH_COMMIT_HASH'"
