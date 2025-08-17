#!/usr/bin/env bash

# Usage: bash bootup.bash $*
# Options will be passed on to AlertWatch

# The system image calls this when the Orbbec boots up
# relaunch-alertwatch.bash calls this if AlertWatch crashes
# You can call it manually if you want AlertWatch to run inside screen
# Give X11 server 10 seconds to fully initialize 
sleep 10
export DISPLAY=:0
BOOTUP_LOG="$HOME/VirtuSense/VirtuAlert/bootup_log.txt"

rm "$BOOTUP_LOG"
# Lock the screen *immediately* after login but before starting AlertWatch.
# Unfortunately xscreensaver starts from /etc/xdg/autostart, which is
# actually launched after bootup.bash. So we have to wait on it.

if command -v xscreensaver-command; then
	until RESULT=$({ xscreensaver-command -lock 1> /dev/null; } 2>&1)
	do
		echo "$RESULT"
		
		if [ "$RESULT" == "xscreensaver-command: already locked." ]; then
			break
		fi
	done
fi

# Symlink the power manager config file and rename it into place

XFCE_CONFIG_DIR="$HOME/.config/xfce4/xfconf/xfce-perchannel-xml"
POWER_MAN_VERSIONED="$HOME/VirtuSense/VirtuAlert/installed-version/AlertWatch/xfce4-power-manager.xml"
POWER_MAN_TEMP="$XFCE_CONFIG_DIR/power-man-temp"

ln -s "$POWER_MAN_VERSIONED" "$POWER_MAN_TEMP"
mv "$POWER_MAN_TEMP" "$XFCE_CONFIG_DIR/xfce4-power-manager.xml"

# check if the X11 server is initialized, wait if not initialized
MAX_WAIT_SECONDS=30
wait_time=0
while [ $wait_time -lt $MAX_WAIT_SECONDS ]; do
	if pgrep -x "Xorg" >/dev/null; then
		echo 'X11 server is initialized' >> "$BOOTUP_LOG"
		break
	else
		echo 'Waiting for X11 server to initialize' >> "$BOOTUP_LOG"
		sleep 1
		wait_time=$((wait_time + 1))
	fi
done

# Disable the screen saver
xset s -dpms
xset s off
xset s noblank
xset s noexpose

echo 'Screensaver diabled' >> "$BOOTUP_LOG"

#dd if=/dev/urandom bs=1 count=8 | base64 >> $BOOTUP_LOG

# Mounts the SD card synchronously

# Mount the SD card
mount /media/ubuntu/VST_SD || true
mount /media/ubuntu/VST_SD_config || true

#echo "Mounted SD card" >> $BOOTUP_LOG

# Go to whatever directory AlertWatch wants to launch from
cd ~/VirtuSense/VirtuAlert/ || exit

# This won't make sense on NUC
screen -dmS AlertWatch bash -c 'LD_LIBRARY_PATH=installed-version/Alert exec installed-version/AlertWatch/AlertWatch --crash-recovery'

# Launch AlertWatch in a detached 'screen' session
# Since it's in a screen we can re-attach and stop / inspect
# AlertWatch later.
# screen -dmS AlertWatch installed-version/AlertWatch/AlertWatch --crash-recovery "$@"

#rm watchdog.log
#build/AlertWatch 2> watchdog-debug.log

echo "Launched AlertWatch, bootup.bash exiting." >> "$BOOTUP_LOG"
