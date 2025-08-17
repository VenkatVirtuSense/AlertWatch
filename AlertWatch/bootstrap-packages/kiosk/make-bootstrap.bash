#!/usr/bin/env bash
# Usage: bash ./make-bootstrap.bash
# Takes about 3 seconds. Makes a tarball about 80 MB.

shellcheck "$0"

set -euo pipefail
IFS=$'\n\t'

AWK_VERSION="v2023-04Apr-17-7d78ea7e-x86_64"

# Set up a source directory, a build directory, and the location of the
# final bootstrap tarball

SOURCE_DIR="$PWD"

TAR_NAME="bootstrap-kiosk.tar.gz"
TAR_OUTPUT="$SOURCE_DIR/$TAR_NAME"

BUILD_DIR=build_5EDCXW7N

shellcheck install-bootstrap.bash

echo "$(date +%Y-%m%b-%d) $(sha384sum "$0" | cut --bytes 1-8)" > make-bootstrap-info.txt

rm -rf "$BUILD_DIR"
mkdir "$BUILD_DIR"
pushd "$BUILD_DIR"

# This first one is not `-p` so it'll fail if the dir already exists for some
# unforeseen reason

mkdir "VirtuSense"
mkdir --parents "VirtuSense/AlertWatchKiosk/version-tarballs"
mkdir --parents "VirtuSense/chromium-packages"

# In the build dir, hard-link big files, copy in small files

ln "$HOME/VirtuSense/chromium-packages/chromium-common_104.0.5112.79-1~deb11u1_amd64.deb" "VirtuSense/chromium-packages/"
ln "$HOME/VirtuSense/chromium-packages/chromium_104.0.5112.79-1~deb11u1_amd64.deb" "VirtuSense/chromium-packages/"
ln "$HOME/VirtuSense/chromium-packages/libjpeg62-turbo_2.0.6-4_amd64.deb" "VirtuSense/chromium-packages/"
ln "$HOME/VirtuSense/chromium-packages/libjsoncpp24_1.9.4-4_amd64.deb" "VirtuSense/chromium-packages/"
ln "$HOME/VirtuSense/chromium-packages/libre2-9_20210201+dfsg-1_amd64.deb" "VirtuSense/chromium-packages/"
ln "$HOME/VirtuSense/chromium-packages/libwebpmux3_0.6.1-2.1_amd64.deb" "VirtuSense/chromium-packages/"
ln "$HOME/VirtuSense/chromium-packages/sse3-support_6_amd64.deb" "VirtuSense/chromium-packages/"

ln "$HOME/VirtuSense/alert_watch_kiosk_releases/saved/AlertWatchKiosk-$AWK_VERSION.tar.gz" "VirtuSense/AlertWatchKiosk/version-tarballs"

pushd "$SOURCE_DIR"
	rsync --links --recursive --verbose "payload/" "$BUILD_DIR/"

	mv \
	"make-bootstrap-info.txt" \
	"$BUILD_DIR/"
popd

echo "f0c62074a71cd0c2ebaf343e1f689950b4d299f400fc348865ebd1208699ea1bd4fbd24335b958996bbf0d801ebb912d  VirtuSense/chromium-packages/chromium-common_104.0.5112.79-1~deb11u1_amd64.deb" | sha384sum --check
echo "34a9a2152730d6d129659ea9a8a38c6e42f940bbeb22d997d051a6fa385cb4e834433fbbde1e4f12a80a4741d425e62e  VirtuSense/chromium-packages/chromium_104.0.5112.79-1~deb11u1_amd64.deb" | sha384sum --check
echo "aeb98d7af6cc097c47e46d3361f70e5f7f097f521c5d09eaf4093e6eec4ea0400852cc5ecd888595c128209a3666de72  VirtuSense/chromium-packages/libjpeg62-turbo_2.0.6-4_amd64.deb" | sha384sum --check
echo "3e645a74cc2de5188230a7f8317a036a7058ad7b6001a88238b3e12db9886d53b17935b31bf6051907a03235bbfeb61a  VirtuSense/chromium-packages/libjsoncpp24_1.9.4-4_amd64.deb" | sha384sum --check
echo "a43300b3d7c61e6d0bc3087917f580a9426223e3c76f296f3407036651ed276690045b1ba97af1bae8a5deaa91faeae1  VirtuSense/chromium-packages/libre2-9_20210201+dfsg-1_amd64.deb" | sha384sum --check
echo "1abaab2f330229ac41cbb9f54dbb03ebc8069bcf280bb4f3a37e68858724fd4d88bfe601b1f33cff2361c1d8ce53ab62  VirtuSense/chromium-packages/libwebpmux3_0.6.1-2.1_amd64.deb" | sha384sum --check
echo "f7f0ff07954c16db83f63a9b41c76e45dd9ce823460a8cab7fe06a826fd4c6fbcf5ba7fe0a30ee2a11d174f47d4bedf6  VirtuSense/chromium-packages/sse3-support_6_amd64.deb" | sha384sum --check

# echo "12a591b8bd2190520ef722fc54667cf07d418d1e5fec76f994223a065451afd12da63a1f6fc346a97d36466fa284258d  VirtuSense/AlertWatchKiosk/version-tarballs/AlertWatchKiosk-$AWK_VERSION.tar.gz" | sha384sum --check

# build the tarball

find . -print0 | \
sort -z -r | \
tar --mtime='1970-01-01' --no-recursion --null -T - -cf - | \
gzip --rsyncable -n \
> "$TAR_OUTPUT.temp"

mv "$TAR_OUTPUT.temp" "$TAR_OUTPUT"

popd

du -h "$TAR_NAME"
