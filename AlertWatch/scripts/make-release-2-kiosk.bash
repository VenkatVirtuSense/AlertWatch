#!/usr/bin/env bash

# For human use

# Usage: bash scripts/make-release-2-kiosk.bash e0c1101ac
# Run from ~/VirtuSense/AlertWatch/AlertWatch on a dev NUC / laptop

# Copied from make-release-2.bash

# Unofficial "strict mode" for Bash
set -euo pipefail
IFS=$'\n\t'

# Fail if there's any warnings from the linter about this script
shellcheck "$0"

# Interesting variables
TIME=$(date "+%Y-%m%b-%d_%H-%M-%S")
ALERT_WATCH_COMMIT="$1"

PLATFORM=x86_64
ALERT_WATCH_REPO="$HOME/VirtuSense/AlertWatch"

export ALERT_WATCH_REPO
export PLATFORM

# Resolve the commitishs since the commits goes in the version name

pushd "$ALERT_WATCH_REPO" > /dev/null
	git fetch || true
	ALERT_WATCH_COMMIT=$(git rev-parse "$ALERT_WATCH_COMMIT")
popd > /dev/null

ALERT_WATCH_COMMIT_SHORT=$(echo "$ALERT_WATCH_COMMIT" | cut -b -8)

SHORT_TIME=$(date "+%Y-%m%b-%d")
VERSION="v$SHORT_TIME-$ALERT_WATCH_COMMIT_SHORT-$PLATFORM"
WORKING_DIR=~/VirtuSense/alert_watch_kiosk_releases/$TIME

echo "Building $VERSION..."

mkdir -p ~/VirtuSense/alert-releases

bash scripts/make-release-4-kiosk.bash \
"$ALERT_WATCH_COMMIT" \
"$VERSION" \
"$WORKING_DIR"

echo "Built $VERSION."

