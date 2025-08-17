#!/usr/bin/env bash

MAIN_DIR="$1"

mkdir -p "$MAIN_DIR"
cd "$MAIN_DIR"

mkdir -p versions
chmod -R u+w versions
rm -rf versions

rm -f installed-version
rm -f VsAlertSettings.xml
