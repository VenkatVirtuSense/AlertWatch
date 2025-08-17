#!/usr/bin/env bash
# Usage: bash ./install-bootstrap.bash $SERIAL_NUMBER

set -euo pipefail
IFS=$'\n\t'

SERIAL_NUMBER="$1"

main() {
	INSTALL_BOOTSTRAP_INFO="$(date +%Y-%m%b-%d) $(sha384sum "$0" | cut -b 1-8)"
	EXPECTED_PACKAGE_HASH="17131a093dc0bba4ef2205163c6cd3f46871bd281eb76651c81ff8f31d2a849db46fca09fa12f790a53cd4c2ad6598cd"
	
	AWK_VERSION="v2023-04Apr-17-7d78ea7e-x86_64"
	
	# Verify SHA384 on the tarball

	# To be able to execute this script from anywhere including a thumbdrive
	# make dir ~/VirtuSense and copy bootstrap-kiosk.tar.gz to it
	mkdir -p "$HOME/VirtuSense"
	cp bootstrap-kiosk.tar.gz "$HOME/VirtuSense"
	
	echo "$EXPECTED_PACKAGE_HASH  $HOME/VirtuSense/bootstrap-kiosk.tar.gz" | sha384sum --check
	
	# tar -C "$HOME" -xvf "$HOME/VirtuSense/bootstrap-kiosk.tar.gz" below method preservers symlink ~/VirtuSense
	mkdir -p "$HOME/temp_extract"
	tar -C "$HOME/temp_extract" -xvf "$HOME/VirtuSense/bootstrap-kiosk.tar.gz"
	rsync -av --remove-source-files "$HOME/temp_extract/VirtuSense/" "$HOME/VirtuSense/"
	rm -r "$HOME/temp_extract"
	
	pushd ~/VirtuSense/AlertWatchKiosk
	
	# Disable auto-start
	
	systemctl --user stop    AlertWatchKiosk || true
	systemctl --user disable AlertWatchKiosk || true
	rm --force "$HOME/.config/systemd/user/AlertWatchKiosk.service"
	
	# Delete the version dir so that the script will be idempotent
	
	chmod --quiet -R u+w "versions/$AWK_VERSION" || true
	rm -rf "versions/$AWK_VERSION"
	
	# Unpack AlertWatchKiosk
	
	tar --delay-directory-restore -xzf "version-tarballs/AlertWatchKiosk-$AWK_VERSION.tar.gz"
	ln -T -s --force "versions/$AWK_VERSION/" installed-version
	
	# Set up autostart
	
	mkdir --parents ~/.config/systemd/user/
	cp "$PWD/installed-version/AlertWatch/AlertWatchKiosk_x86_64.service" "$HOME/.config/systemd/user/AlertWatchKiosk.service"
	systemctl --user daemon-reload
	
	# Keep all the sudo stuff together to avoid repeated prompts
	
	sudo apt update
	
	sudo systemctl stop    unattended-upgrades
	sudo systemctl disable unattended-upgrades

	sudo apt remove \
	openssh-client \
	snapd \
	unclutter-startup -y
	
	sudo apt install -y \
	libqt5network5 \
	libqt5xml5 \
	libsnappy1v5 \
	openssh-server \
	pv \
	screen \
	unclutter
	
	pushd ~/VirtuSense/chromium-packages

	sudo dpkg --install \
	chromium-common_104.0.5112.79-1~deb11u1_amd64.deb \
	chromium_104.0.5112.79-1~deb11u1_amd64.deb \
	libjpeg62-turbo_2.0.6-4_amd64.deb \
	libjsoncpp24_1.9.4-4_amd64.deb \
	libre2-9_20210201+dfsg-1_amd64.deb \
	libwebpmux3_0.6.1-2.1_amd64.deb \
	sse3-support_6_amd64.deb || echo "chromium install failed"
	
	popd

	# fix any missing dependencies from the chromium install
  sudo apt-get --fix-broken install -y
	
	sed -i "s/SKJA3E4T/$SERIAL_NUMBER/g" watchdog-config-local.json
	
	systemctl --user restart AlertWatchKiosk
	systemctl --user enable  AlertWatchKiosk
	
	echo "$INSTALL_BOOTSTRAP_INFO $(cat ~/make-bootstrap-info.txt) $(sha384sum ~/bootstrap-kiosk.tar.gz | cut --bytes 1-8)" >> ~/install-bootstrap.log
	
	echo "install-bootstrap.bash succeeded"
	echo "The kiosk should report to ACS whenever it has Wi-Fi"
}

main "$@"
