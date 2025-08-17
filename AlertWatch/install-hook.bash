#!/usr/bin/env bash

set -x

set -euo pipefail

VERSION="$1"

LOG="VST_SD/alert_watch_logs/install-hook.txt"

echo "Running install hook" > "$LOG"
echo "Version: $VERSION" >> "$LOG"

# Do a sync here so that old versions will get some of the updater corruption fix
sync

if [ -f "versions/$VERSION.partial/versions/$VERSION/NUC-AWSGreenGrass-Fleet-Setup/aws-fleet.py" ]; then
    cd "versions/$VERSION.partial/versions/$VERSION/NUC-AWSGreenGrass-Fleet-Setup"
    sudo python3 aws-fleet.py
    cd -
fi

if [ -f "versions/$VERSION/NUC-AWSGreenGrass-Fleet-Setup/aws-fleet.py" ]; then
    cd "versions/$VERSION/NUC-AWSGreenGrass-Fleet-Setup"
    sudo python3 aws-fleet.py
    cd -
fi

"versions/$VERSION.partial/versions/$VERSION/AlertWatch/AlertWatch" install-hook "$VERSION" || true
"versions/$VERSION/AlertWatch/AlertWatch" install-hook "$VERSION" || true

