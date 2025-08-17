#!/usr/bin/env bash

set -euo pipefail

cd ~/VirtuSense/AlertWatchKiosk
screen -dmS AlertWatchKiosk bash -c 'installed-version/AlertWatch/AlertWatch --crash-recovery'
