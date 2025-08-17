#!/usr/bin/env bash
# Use: bash ./install.bash

set -euo pipefail
IFS=$'\n\t'

shellcheck "$0"

echo "Checking that ntp.conf wasn't already modified..."
echo "f03d7e4a1b6c1bea0c3ba9b42d7a81278d09aa2b74a66c3ce36949f02ca76328  /etc/ntp.conf" | sha256sum -c

echo "Checking integrity of new ntp.conf..."
echo "211c2ae58c9e04acc3679b0cb97979e01836ef13b63128e332e854cd18a50237  ./ntp.conf" | sha256sum -c

echo "Stopping NTP..."
sudo systemctl stop ntp

echo "Backing up ntp.conf somewhere..."
sudo mv /etc/ntp.conf /etc/ntp.conf.old.f03d7e4a

echo "Copying new ntp.conf in..."
sudo cp ./ntp.conf /etc/ntp.conf

echo "Forcing sync..."
sudo ntpd -gq

echo "Restarting NTP..."
sudo systemctl start ntp
