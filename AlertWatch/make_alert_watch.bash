#!/usr/bin/env bash

# Not for human use.
# Humans should use make-release-2.bash.
# This script is called by make_release_5 inside the build_env Docker container.

# This script is versioned with AlertWatch. If you want to build
# AlertWatch 12341234, do a `git checkout 12341234` or use 
# `git archive` to do a tarpipe checkout, then build AlertWatch with the
# make_alert_watch.bash that you just checked out.
# This script only knows how to build AlertWatch.

# Usage: PLATFORM=nuc bash make_alert_watch.bash 12341234

set -euo pipefail
IFS=$'\n\t'
shellcheck "$0"
export LC_ALL="C"
export QT_SELECT=qt5

ALERT_WATCH_COMMIT="$1"

PLATFORM_NORMALIZED="$PLATFORM"
if [ "$PLATFORM" == "orbbec" ]; then
	PLATFORM_NORMALIZED=persee
fi
if [ "$PLATFORM" == "x86_64" ]; then
	PLATFORM_NORMALIZED=nuc
fi

# If we can't create this directory, bail out. make_release_5 should always
# check us out into a clean working dir, and a human debugger will know what
# to check for.

mkdir build_GJXXM2NY

# Check all scripts that will get packaged with AlertWatch

shellcheck \
bootup.bash \
bootup-minus-one.bash \
del-version.bash \
connect-to-wifi.bash \
install-hook.bash \
install-version.bash \
flip-and-relaunch.bash \
flip-symlink.bash \
flip-symlink-2.bash \
relaunch-alertwatch.bash \
wait-alertwatch-exit.bash \
setup-hdmi-emulator.bash \
setup-swap-memory.bash

(
cd build_GJXXM2NY || exit

# Make the directory that we'll end up tarring

mkdir package
mkdir package/AlertWatch
mkdir package/dropbear

# Start moving things in
# This actually writes into the Alert directory, oops

if   [ "$PLATFORM_NORMALIZED" == "persee" ]; then
	tar -xf ../assets/alert_dependencies_persee.tar.gz -C package
elif [ "$PLATFORM_NORMALIZED" == "nuc" ]; then
	tar -xf ../assets/alert_dependencies_nuc.tar.gz -C package
elif [ "$PLATFORM_NORMALIZED" == "persee-plus" ]; then
	tar -xf ../assets/alert_dependencies_persee_plus.tar.gz -C package
else
	echo "WSYGYCKM This AlertWatch commit doesn't know how to build for $PLATFORM_NORMALIZED"
	exit 1
fi

tar -xf ../assets/OrbbecRecorder.tar.gz -C package/Alert
rsync -r ../assets/configure_flirc/ package/AlertWatch/configure_flirc/
)

cp \
	100-orbbec.rules \
	100-nuc.rules \
	config.key \
	connect-to-wifi.lua \
	AlertWatch.desktop \
	assets/cacert.pem \
	assets/vst-chromium-default-page.html \
	bootup.bash \
	bootup-minus-one.bash \
	connect-to-wifi.bash \
	del-version.bash \
	disable-numpads.lua \
	flip-and-relaunch.bash \
	flip-symlink.bash \
	flip-symlink-2.bash \
	install-hook.bash \
	keyring.json \
	keyring-configs.json \
	orbbec-usb.rules \
	public.key \
	relaunch-alertwatch.bash \
	setup-hdmi-emulator.bash \
	setup-swap-memory.bash \
	scripts/install-vst-agent-arm.bash \
	scripts/install-vst-agent-persee-plus.bash \
	scripts/install-vst-agent-x86_64.bash \
	stop-alert-watch.bash \
	systemd/AlertWatchKiosk_x86_64.service \
	wait-alertwatch-exit.bash \
	wifi-control-rod.lua \
	xfce4-power-manager.xml \
	scripts/launch-native-kiosk.bash \
	build_GJXXM2NY/package/AlertWatch/



cp scripts/AlertWatch.bash build_GJXXM2NY/package/AlertWatch/AlertWatch

rsync -r assets/certs/ build_GJXXM2NY/package/AlertWatch/certs/
rsync -r configs/ build_GJXXM2NY/package/AlertWatch/configs/

if   [ "$PLATFORM_NORMALIZED" == "nuc" ]; then
	cp \
	assets/dropbear.x64 \
	assets/dropbearkey.x64 \
	build_GJXXM2NY/package/dropbear/
	
	cp \
	assets/chromium-preferences-nuc.json \
	build_GJXXM2NY/package/AlertWatch/
elif [ "$PLATFORM_NORMALIZED" == "persee" ]; then
	cp \
	assets/chromium-preferences.json \
	assets/curl \
	build_GJXXM2NY/package/AlertWatch/
elif [ "$PLATFORM_NORMALIZED" == "persee-plus" ]; then
	cp \
	assets/dropbear.aarch64 \
	assets/dropbearkey.aarch64 \
	build_GJXXM2NY/package/dropbear/
fi

cp \
assets/00-installer-config.yaml \
assets/asound.state \
assets/asoundrc \
assets/alsoftrc \
build_GJXXM2NY/package/AlertWatch/

echo "$ALERT_WATCH_COMMIT" > build_GJXXM2NY/package/AlertWatch/commit.txt
echo "Unknown, see AlertWatch cookie 54GBFHMI" > build_GJXXM2NY/package/AlertWatch/make-release-hash.txt
echo "$PLATFORM" > build_GJXXM2NY/package/AlertWatch/platform.txt

# Build AlertWatch's main exe

cd build_GJXXM2NY || exit
if   [ "$PLATFORM_NORMALIZED" == "nuc" ]; then
	cmake .. -DCMAKE_BUILD_TYPE=Release -DVST_ALERT_NUC:bool=true
elif [ "$PLATFORM_NORMALIZED" == "persee" ]; then
	cmake .. -DCMAKE_BUILD_TYPE=Release -DVST_ALERT_PERSEE:bool=true
elif [ "$PLATFORM_NORMALIZED" == "persee-plus" ]; then
	cmake .. -DCMAKE_BUILD_TYPE=Release -DVST_ALERT_PERSEE_PLUS:bool=true
fi
make -j 4

# Run automatic tests

mkdir -p installed-version/AlertWatch

# set up config files for watchdog-config test
cp -r package/AlertWatch/configs/ installed-version/AlertWatch/configs/
ln -s "$PWD/package/AlertWatch/configs/products/sensor.json" installed-version/watchdog-config-product.json

cp -r "$HOME/VirtuSense/VirtuAlert/alert_watch_persistent/" "$PWD"

if [ "$PLATFORM_NORMALIZED" == "persee" ]; then
	# This is the wrong path, but I'm not sure where the VA build is when this
	# script runs
	export LD_LIBRARY_PATH="$HOME/eclipse-workspace/VirtuAlertOrbbec/assets/arm"
	ln -s "$HOME/VirtuSense/alert-watch-qt/AlertWatch/assets/curl" installed-version/AlertWatch/
fi

touch "api-key.txt"
./AlertWatch release-tests

mv AlertWatch package/AlertWatch/AlertWatch-binary

(
cd package || exit
find . -print0 | \
sort -z | \
tar --mtime='1970-01-01' --no-recursion --null -T - -cf - > ../AlertWatch.tar.temp
)

mv AlertWatch.tar.temp AlertWatch.tar
