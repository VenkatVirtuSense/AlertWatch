#!/usr/bin/env bash
# Usage: bash ./make-bootstrap.bash

shellcheck "$0"

set -euo pipefail
IFS=$'\n\t'

ALERT_VERSION="v2021-04Apr-07-c56e40fa-be7ac3e0-orbbec"

# Set up a source directory, a build directory, and the location of the
# final bootstrap tarball

SOURCE_DIR="$PWD"

TAR_NAME="bootstrap-persee.tar.gz"
TAR_OUTPUT="$SOURCE_DIR/$TAR_NAME"

BUILD_DIR=build_DKUUXADR

shellcheck payload/install-bootstrap.bash

echo "$(date +%Y-%m%b-%d) $(sha256sum "$0" | cut -b 1-8)" > make-bootstrap-info.txt

rm -rf "$BUILD_DIR"
mkdir "$BUILD_DIR"
pushd "$BUILD_DIR"

mkdir -p "VirtuSense/VirtuAlert/version-tarballs"

# In the build dir, hard-link big files that aren't in Git, copy in small files that are.

ln "$HOME/VirtuSense/alert-releases/saved/VirtuAlert-$ALERT_VERSION.tar.gz" VirtuSense/VirtuAlert/version-tarballs/

pushd "$SOURCE_DIR"

rsync --links -rv payload/ $BUILD_DIR/

mv make-bootstrap-info.txt \
"$BUILD_DIR/"

popd

# Verify SHA256 on big files

echo "35e2b37ce8e305ae44e667ec452c72a1adbbcbef1829ec5f94201d5b779cc923  /home/user/VirtuSense/alert-releases/saved/VirtuAlert-v2021-04Apr-07-c56e40fa-be7ac3e0-orbbec.tar.gz" | sha256sum --check

# Build the tarball

tar -czf "$TAR_OUTPUT" .

popd

du -h "$TAR_NAME"
