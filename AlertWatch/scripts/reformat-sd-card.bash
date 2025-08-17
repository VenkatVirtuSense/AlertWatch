#!/usr/bin/env bash
# Usage: ./reformat-sd-card-00.bash
# Don't use with sudo

set -euo pipefail

# Make sure we have sudo, we'll need it in a second
sudo touch /

# Mount the SD card so that unmounting will succeed exactly once
mount /media/ubuntu/VST_SD || true

# Delete the AW lock file so that it can restart instantly
rm -f AlertWatch.lock

# Stop AW and VA
installed-version/AlertWatch/stop-alert-watch.bash

# Unmount the SD - It may take a couple tries
while ! sudo umount /media/ubuntu/VST_SD/
do
	sleep 0.25
done

# Restart AW and let everything write to internal memory for now
screen -dmS AlertWatch installed-version/AlertWatch/AlertWatch --crash-recovery

# Format the SD card
sudo mkfs.ext4 /dev/mmcblk1p1

# Mount the SD, now ext4
mount /media/ubuntu/VST_SD
sudo chown ubuntu /media/ubuntu/VST_SD

# Restart VA only
pkill --full VirtuAlertOrbbec || true

echo "Success"
