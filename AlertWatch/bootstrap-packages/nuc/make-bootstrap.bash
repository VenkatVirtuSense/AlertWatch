#!/usr/bin/env bash
# Usage: bash ./make-bootstrap.bash
# This should only take about 2 seconds to run

shellcheck "$0"

set -euo pipefail
IFS=$'\n\t'

ALERT_VERSION="v2021-03Mar-29-fb9377c7-be7ac3e0-nuc"

# Set up a source directory, a build directory, and the location of the
# final bootstrap tarball

SOURCE_DIR="$PWD"

TAR_NAME="bootstrap-nuc.tar.gz"
TAR_OUTPUT="$SOURCE_DIR/$TAR_NAME"

BUILD_DIR=build_R4TMQPZD

shellcheck payload/install-bootstrap.bash

echo "$(date +%Y-%m%b-%d) $(sha256sum "$0" | cut -b 1-8)" > make-bootstrap-info.txt

rm -rf "$BUILD_DIR"
mkdir "$BUILD_DIR"
pushd "$BUILD_DIR"

# This first one is not `-p` so it'll fail if the dir already exists for some
# unforeseen reason

mkdir VirtuSense
mkdir -p "VirtuSense/k4a/deb"
mkdir -p "VirtuSense/downloads"
mkdir -p "VirtuSense/openvino"
mkdir -p "VirtuSense/VirtuAlert/version-tarballs"

# In the build dir, hard-link big files, copy in small files

ln "$HOME/VirtuSense/k4a/deb/k4a-tools_1.4.1_amd64.deb" VirtuSense/k4a/deb/
ln "$HOME/VirtuSense/k4a/deb/libk4a1.4_1.4.1_amd64.deb" VirtuSense/k4a/deb/
ln "$HOME/VirtuSense/teamviewer-host_amd64.deb" VirtuSense/downloads/
ln "$HOME/VirtuSense/alert-releases/saved/VirtuAlert-$ALERT_VERSION.tar.gz" VirtuSense/VirtuAlert/version-tarballs/
ln "$HOME/VirtuSense/openvino/samples/benchmark_app/ir_dir/bvlc_googlenet.bin" VirtuSense/openvino/

pushd "$SOURCE_DIR"

rsync --links -rv payload/ $BUILD_DIR/

mv make-bootstrap-info.txt \
"$BUILD_DIR/"

popd

# Verify SHA256 on big files

echo "6f5034373c1a02bc822206c1491a444d3d70c224834146469784c7b8d962347f  VirtuSense/k4a/deb/k4a-tools_1.4.1_amd64.deb" | sha256sum --check
echo "c1c63f81641eed1326136a44e5a5fd229e1e6315b2b20b2dddb5523a556c9329  VirtuSense/k4a/deb/libk4a1.4_1.4.1_amd64.deb" | sha256sum --check
echo "20640d255e49aad4b6a0242cfe3568ecb3fe5e98061aa8b28fc7a5bea2a9c9c6  VirtuSense/downloads/teamviewer-host_amd64.deb" | sha256sum --check

echo "02fddb67f3b007bc9552a95d208da9895818173c30297ab4e2c55e1574e72cb3 VirtuSense/VirtuAlert/version-tarballs/VirtuAlert-$ALERT_VERSION.tar.gz" | sha256sum --check

echo "b3d6d35e19e545972bd1534e2265354adfc7bfa8037cbbfcb15c35a58e0f781c  VirtuSense/downloads/GPG-PUB-KEY-INTEL-OPENVINO-2021" | sha256sum --check

echo "1de9331d59fb5d90c33e053290de269cfb71e0ab1809846e992e5f2b3b8db3fd  VirtuSense/openvino/bvlc_googlenet.bin" | sha256sum --check

# Build the tarball

tar -czf "$TAR_OUTPUT" .

popd

du -h "$TAR_NAME"
