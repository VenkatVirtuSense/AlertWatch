#!/usr/bin/env bash

set -euo pipefail

# Make sure we have sudo
sudo touch /

# Native Kiosk app will be in ~/VirtuSense/NativeKiosk/installed-version
chmod +x ~/VirtuSense/NativeKiosk/installed-version/KioskDesktop
# launch native kiosk with bash
sudo ~/VirtuSense/NativeKiosk/installed-version/KioskDesktop > ~/VirtuSense/NativeKiosk/installed-version/kiosk_output_log_$(date +%Y-%m-%d_%H-%M-%S).txt 2>&1


