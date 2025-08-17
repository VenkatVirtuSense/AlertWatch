#!/usr/bin/env bash
# Check this over with 'shellcheck' when you update it.

# Before running, remember to setup wifi or ethernet on the Orbbec.
# Remember to edit /etc/hosts so sudo isn't slow

# Unofficial "strict mode" for Bash
set -euo pipefail
IFS=$'\n\t'

# Remove some junk we don't need
# sudo apt remove \
# cups cups-core-drivers cups-daemon cups-server-common libcups2 \
# libcupsimage2 libcupsmime1

# Update package list, upgrade all packages, install new ones
sudo apt update

# Do NTP first so the clock is fixed
sudo apt-get -y install ntp
sudo systemctl enable ntp

# Set up the ubuntu-toolchain repo
sudo apt install -y software-properties-common

sudo add-apt-repository -y ppa:ubuntu-toolchain-r/test
sudo add-apt-repository -y ppa:jonathonf/gcc-7.1

sudo apt update
sudo apt -y upgrade

# Alphabetic order
sudo apt-get -y install \
 curl g++-7 libcurl3-gnutls \
 libjasper-dev libqt5core5a libqt5network5 libqt5xml5 \
 lua5.3 nano netcat pv screen \

NETWORKING_SERVICE_FILE=/etc/systemd/system/network-online.target.wants/networking.service
NETWORKING_SERVICE_TEMP=/run/user/1000/networking.service.temp

# Make NTP start faster after boot
cp $NETWORKING_SERVICE_FILE $NETWORKING_SERVICE_TEMP
sudo sed -i "s/TimeoutStartSec=5min/TimeoutStartSec=1s/" $NETWORKING_SERVICE_TEMP
sudo mv $NETWORKING_SERVICE_TEMP $NETWORKING_SERVICE_FILE

# Auto login with no password
LIGHTDM_FILE=/etc/lightdm/lightdm.conf.d/autologin.conf
LIGHTDM_TEMP=lightdm.conf.temp

rm -f $LIGHTDM_TEMP
echo "[SeatDefaults]" >> $LIGHTDM_TEMP
echo "autologin-user=ubuntu" >> $LIGHTDM_TEMP
sudo mv $LIGHTDM_TEMP $LIGHTDM_FILE

sudo groupadd -fr autologin
sudo gpasswd -a ubuntu autologin

# TODO: Disable screensaver

# Disable unnecessary system logs that use a bunch of space
SYSLOG_FILE=/etc/rsyslog.d/01-blocklist.conf
SYSLOG_TEMP=01-blocklist.conf.temp

rm -f $SYSLOG_TEMP
echo ":msg,contains \"baud is 115200\" ~" >> $SYSLOG_TEMP
sudo mv $SYSLOG_TEMP $SYSLOG_FILE

sudo service rsyslog restart

# Create folder in /run for heartbeat and other IPC things
TMPFILES_FILE=/usr/lib/tmpfiles.d/virtualert.conf
TMPFILES_TEMP=virtualert.conf.temp

rm -f $TMPFILES_TEMP
echo "d /run/virtualert 0755 ubuntu ubuntu - -" >> $TMPFILES_TEMP
sudo mv $TMPFILES_TEMP $TMPFILES_FILE

# Copy udev rules for the depth camera
sudo cp orbbec-usb.rules /etc/udev/rules.d/558-orbbec-usb.rules

# Symlink numpad rules
NUMPAD_SYMLINK=/etc/udev/rules.d/100-numpad.rules

sudo rm -f $NUMPAD_SYMLINK
sudo ln -s /home/ubuntu/VirtuSense/VirtuAlert/installed-version/100-numpad.rules $NUMPAD_SYMLINK

# Make sure the SD card can be mounted by the user
FSTAB=/etc/fstab
FSTAB_TEMP=fstab.temp
SD_PATH=/media/ubuntu/VST_SD

rm -f $FSTAB_TEMP
echo "/dev/mmcblk1p1 $SD_PATH ext3 noauto,user 0 0" >> $FSTAB_TEMP
sudo mv $FSTAB_TEMP $FSTAB

sudo mkdir -p $SD_PATH
sudo chown ubuntu $SD_PATH

# Start bootup.bash when the xfce4 desktop logs in
AUTOSTART_DIR=/home/ubuntu/.config/autostart
mkdir -p $AUTOSTART_DIR
AUTOSTART_FILE=$AUTOSTART_DIR/AlertWatch.desktop

rm -f $AUTOSTART_FILE
ln -s /home/ubuntu/VirtuSense/VirtuAlert/installed-version/AlertWatch/AlertWatch.desktop $AUTOSTART_FILE

# Disable screensaver / display power off (probably)
POWER_TEMP=xfce4-power-manager.xml.temp

rm -f $POWER_TEMP
cp xfce4-power-manager.xml $POWER_TEMP
mv -f $POWER_TEMP /home/ubuntu/.config/xfce4/xfconf/xfce-perchannel-xml/xfce4-power-manager.xml
