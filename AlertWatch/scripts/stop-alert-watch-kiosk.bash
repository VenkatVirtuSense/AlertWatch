#!/bin/bash

pkill -f "installed-version/AlertWatch/relaunch-alertwatch-kiosk.bash" || true
pkill -f "installed-version/AlertWatch/AlertWatch-binary" || true
pkill -f "installed-version/AlertWatch/AlertWatch" || true
