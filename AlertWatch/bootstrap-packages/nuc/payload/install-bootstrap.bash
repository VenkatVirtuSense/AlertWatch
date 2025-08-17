#!/usr/bin/env bash
# To use: bash ./install-bootstrap.bash

set -euo pipefail
IFS=$'\n\t'

INSTALL_BOOTSTRAP_INFO="$(date +%Y-%m%b-%d) $(sha256sum "$0" | cut -b 1-8)"

cd ~/VirtuSense/VirtuAlert

ALERT_VERSION="v2021-03Mar-29-fb9377c7-be7ac3e0-nuc"

# Verify SHA256 on dependencies

pushd ~

echo "6f5034373c1a02bc822206c1491a444d3d70c224834146469784c7b8d962347f  VirtuSense/k4a/deb/k4a-tools_1.4.1_amd64.deb" | sha256sum --check
echo "c1c63f81641eed1326136a44e5a5fd229e1e6315b2b20b2dddb5523a556c9329  VirtuSense/k4a/deb/libk4a1.4_1.4.1_amd64.deb" | sha256sum --check
echo "20640d255e49aad4b6a0242cfe3568ecb3fe5e98061aa8b28fc7a5bea2a9c9c6  VirtuSense/downloads/teamviewer-host_amd64.deb" | sha256sum --check

echo "02fddb67f3b007bc9552a95d208da9895818173c30297ab4e2c55e1574e72cb3  VirtuSense/VirtuAlert/version-tarballs/VirtuAlert-$ALERT_VERSION.tar.gz" | sha256sum --check

echo "b3d6d35e19e545972bd1534e2265354adfc7bfa8037cbbfcb15c35a58e0f781c  VirtuSense/downloads/GPG-PUB-KEY-INTEL-OPENVINO-2021" | sha256sum --check

popd

chmod --quiet -R u+w "versions/$ALERT_VERSION" || true
rm -rf "versions/$ALERT_VERSION"
tar --delay-directory-restore -xzf "version-tarballs/VirtuAlert-$ALERT_VERSION.tar.gz"

bash versions/$ALERT_VERSION/AlertWatch/stop-alert-watch.bash
ln -T -s --force "versions/$ALERT_VERSION/" installed-version

mkdir -p ~/.config/autostart
ln -s --force "$PWD/installed-version/AlertWatch/AlertWatch.desktop" ~/.config/autostart/

# Keep all the sudo stuff together to avoid repeated password prompts

sudo apt-key add ~/VirtuSense/downloads/GPG-PUB-KEY-INTEL-OPENVINO-2021
echo "deb https://apt.repos.intel.com/openvino/2021 all main" | sudo tee /etc/apt/sources.list.d/intel-openvino-2021.list

sudo rsync -rv ~/VirtuSense/root_payload/ /

sudo systemctl enable ir-keytable-setup
sudo usermod -a -G input "$USER"

echo "d /run/virtualert 0755 $USER $USER - -" > tmpfiles.conf
sudo mv tmpfiles.conf /usr/lib/tmpfiles.d/virtualert.conf

sudo udevadm control --reload-rules
sudo udevadm trigger

sudo apt update

sudo apt install -y \
lightdm \

sudo apt install -y \
cheese \
curl \
diceware \
gnome-system-tools \
intel-opencl-icd \
intel-openvino-runtime-ubuntu20-2021.2.200 \
ir-keytable \
libgflags2.2 \
libopenal1 \
libopencv-video4.2 \
libopencv-videoio4.2 \
libopenni2-0 \
libqt5core5a \
libqt5network5 \
libqt5positioning5 \
libqt5sensors5 \
libqt5webchannel5 \
libqt5webkit5 \
libqt5x11extras5 \
libqt5xml5 \
libsoundio1 \
libusb-1.0-0 \
lightdm \
mousepad \
pv \
python3-numpy \
python3-networkx \
python3-defusedxml \
qml-module-qtgraphicaleffects \
qml-module-qtquick2 \
qml-module-qtquick-controls \
qml-module-qtquick-dialogs \
qml-module-qtquick-layouts \
qml-module-qtquick-privatewidgets \
qml-module-qtquick-window2 \
screen \
v4l2loopback-dkms \
vlc \
wireguard \
wireguard-tools \
xfce4-taskmanager \
xubuntu-core \

sudo apt remove cups
sudo apt autoremove


sudo snap install chromium
sudo snap install docker

pushd ~/VirtuSense/k4a/deb

sudo dpkg -i libk4a1.4_1.4.1_amd64.deb
sudo dpkg -i k4a-tools_1.4.1_amd64.deb

popd

pushd ~/VirtuSense/downloads

sudo dpkg -i teamviewer-host_amd64.deb

popd

echo "{}" > watchdog-config-cloud.json

echo "Input serial number"
read -r SERIAL_NUMBER

sed -i "s/SKJA3E4T/$SERIAL_NUMBER/g" VsAlertSettings-local.xml
sed -i "s/SKJA3E4T/$SERIAL_NUMBER/g" watchdog-config-local.json

installed-version/AlertWatch/bootup.bash

echo "$INSTALL_BOOTSTRAP_INFO $(cat ~/make-bootstrap-info.txt) $(sha256sum ~/bootstrap-nuc.tar.gz | cut -b 1-8)" >> ~/install-bootstrap.log

timedatectl set-timezone America/Chicago

echo "install-bootstrap.bash succeeded"
echo "You may need to reboot to deal with Secure Boot"
