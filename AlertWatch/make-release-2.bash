#!/usr/bin/env bash

# For human use.

# Usage: bash make-release-2.bash 66a77912b 8e1a88f48
# Run from ~/VirtuSense/alert-watch-qt/AlertWatch on a dev Orbbec

# This version of the script can't build versions of AlertWatch older than
# 6a3d29a. If you need to build an older version, check out its commit and
# use the older make-release script.

# Unofficial "strict mode" for Bash

#set -x

set -euo pipefail
IFS=$'\n\t'

# Fail if there's any warnings from the linter about this script
shellcheck "$0"

# Interesting variables
TIME=$(date "+%Y-%m%b-%d_%H-%M-%S")
ALERT_WATCH_COMMIT="$1"
VIRTU_ALERT_COMMIT="$2"
GREENGRASS_PATH="${3:-not_existed_path}"
# Detect Orbbec vs. NUC

PLATFORM=unknown
ALERT_WATCH_REPO="$HOME/VirtuSense/AlertWatch"
VIRTU_ALERT_REPO="$HOME/VirtuSense/VirtuAlertOrbbec"

UNAME_MACHINE=$(uname -m)

if [ "$UNAME_MACHINE" == "armv7l" ]; then
	ALERT_WATCH_REPO="$HOME/VirtuSense/alert-watch-qt"
	VIRTU_ALERT_REPO="$HOME/eclipse-workspace/VirtuAlertOrbbec"
	PLATFORM=orbbec
elif [ "$UNAME_MACHINE" == "x86_64" ]; then
	PLATFORM=nuc
elif [ "$UNAME_MACHINE" == "aarch64" ]; then
	PLATFORM=persee-plus
else
	echo "Can't detect platform, giving up"
	exit 1
fi

export ALERT_WATCH_REPO
export VIRTU_ALERT_REPO
export PLATFORM

# Resolve the commitishs since the commits goes in the version name

pushd "$VIRTU_ALERT_REPO" > /dev/null
	echo "VA submodules:"
	git submodule
	git fetch || true
	VIRTU_ALERT_COMMIT=$(git rev-parse "$VIRTU_ALERT_COMMIT")
popd > /dev/null

pushd "$ALERT_WATCH_REPO" > /dev/null
	echo "AW submodules:"
	git submodule
	git fetch || true
	ALERT_WATCH_COMMIT=$(git rev-parse "$ALERT_WATCH_COMMIT")
popd > /dev/null

ALERT_WATCH_COMMIT_SHORT=$(echo "$ALERT_WATCH_COMMIT" | cut -b -8)
VIRTU_ALERT_COMMIT_SHORT=$(echo "$VIRTU_ALERT_COMMIT" | cut -b -8)

SHORT_TIME=$(date "+%Y-%m%b-%d")
VERSION="v$SHORT_TIME-$VIRTU_ALERT_COMMIT_SHORT-$ALERT_WATCH_COMMIT_SHORT-$PLATFORM"
WORKING_DIR="/media/ubuntu/VST_SD/alert-release-temp-$TIME"

echo "Building $VERSION..."

if [ ! -d "/media/ubuntu/VST_SD" ]; then
	mkdir -p ~/VirtuSense/alert-releases
	WORKING_DIR=~/VirtuSense/alert-releases/$TIME
	if [ -e "$GREENGRASS_PATH" ]; then
		unzip "$GREENGRASS_PATH" -d "$WORKING_DIR"
	fi
fi

bash make-release-4.bash \
"$ALERT_WATCH_COMMIT" "$VIRTU_ALERT_COMMIT" \
"$VERSION" "$WORKING_DIR"

echo "Built $VERSION."
