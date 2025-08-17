#!/usr/bin/env bash
# To use: bash ./install-bootstrap.bash

set -euo pipefail
IFS=$'\n\t'

INSTALL_BOOTSTRAP_INFO="$(date +%Y-%m%b-%d) $(sha256sum "$0" | cut -b 1-8)"

cd ~/VirtuSense/VirtuAlert

ALERT_VERSION="v2021-04Apr-07-c56e40fa-be7ac3e0-orbbec"

# Verify SHA256 on dependencies

pushd ~

echo "35e2b37ce8e305ae44e667ec452c72a1adbbcbef1829ec5f94201d5b779cc923  VirtuSense/VirtuAlert/version-tarballs/VirtuAlert-$ALERT_VERSION.tar.gz" | sha256sum --check

popd

chmod --quiet -R u+w "versions/$ALERT_VERSION" || true
rm -rf "versions/$ALERT_VERSION"
tar --delay-directory-restore -xzf "version-tarballs/VirtuAlert-$ALERT_VERSION.tar.gz"

bash versions/$ALERT_VERSION/AlertWatch/stop-alert-watch.bash
ln -T -s --force "versions/$ALERT_VERSION/" installed-version

# Sudo doesn't work on the current Persee images, and we don't have a root
# paylod right now anyway.
# sudo rsync -rv ~/VirtuSense/root_payload/ /

echo "{}" > watchdog-config-cloud.json

echo "Input serial number"
read -r SERIAL_NUMBER

sed -i "s/SKJA3E4T/$SERIAL_NUMBER/g" VsAlertSettings-local.xml
sed -i "s/SKJA3E4T/$SERIAL_NUMBER/g" watchdog-config-local.json

installed-version/AlertWatch/bootup.bash

echo "$INSTALL_BOOTSTRAP_INFO $(cat ~/make-bootstrap-info.txt) $(sha256sum ~/bootstrap-persee.tar.gz | cut -b 1-8)" >> ~/install-bootstrap.log

echo "install-bootstrap.bash succeeded"
