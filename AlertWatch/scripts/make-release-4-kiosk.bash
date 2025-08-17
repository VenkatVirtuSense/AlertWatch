#!/usr/bin/env bash

# Not for human use.
# Humans should run `scripts/make-release-2-kiosk.bash` from the newest version of AlertWatch.

# This script checks out a version of AlertWatch and make-release-3-kiosk.bash 
# that may be older than ourselves, and builds it.

# Usage: bash scripts/make-release-4-kiosk.bash e0c1101a v2022-12Dec-06-e0c1101a ~/VirtuSense/alert-releases/whatever

# Unofficial "strict mode" for Bash
set -euo pipefail
IFS=$'\n\t'

# Fail if there's any warnings from the linter about this script
shellcheck "$0"

# Set some environment variables for determinism
export LC_ALL="C.UTF-8"

ALERT_WATCH_COMMIT="$1"
VERSION="$2"
WORKING_DIR="$3"

TEMP_DIR="$PWD/make-release-4-temp-AKRODFR3"

rm -rf "$TEMP_DIR"
mkdir "$TEMP_DIR"
mkdir "$TEMP_DIR/AlertWatch"

cd "$ALERT_WATCH_REPO"
git archive --format=tar "$ALERT_WATCH_COMMIT" | tar -x -C "$TEMP_DIR/AlertWatch"

cd "$TEMP_DIR/AlertWatch/AlertWatch"
bash scripts/make-release-3-kiosk.bash "$ALERT_WATCH_COMMIT" "$VERSION" "$WORKING_DIR"

rm -rf "$TEMP_DIR"
