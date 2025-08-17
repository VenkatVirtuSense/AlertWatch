#!/usr/bin/env bash

# Not for human use.
# Humans should use make-release-2.bash.

# Think of this as a version-specific checklist for builds.
# make-release-3 from v2 is not guaranteed to correctly build v1.
# make-release-4 exists to solve this issue. It will check out the old
# version of AlertWatch and call make-release-3 from there.
# Eventually make-release-3 will only ever be called with its own
# version.

# Usage: bash make-release-3.bash 66a77912b 8e1a88f48 v10.9.8 /media/ubuntu/VST_SD/alert-release-whatever
# The first Git commit is for AlertWatch, the second is for VirtuAlert.
# Run from ~/VirtuSense/alert-watch-qt/AlertWatch on a dev Orbbec

# The working dir will be rm -rf'ed and recreated

# Unofficial "strict mode" for Bash

#set -x

set -euo pipefail
IFS=$'\n\t'

# Fail if there's any warnings from the linter about this script
shellcheck "$0"

# Set some environment variables for determinism
export LC_ALL="C.UTF-8"

# Save the checksum of the make-release script itself.
# This isn't foolproof, but it can eliminate the script as a possible
# source of non-determinism.
# MAKE_RELEASE_HASH=$(sha256sum "$0")

PLATFORM_NORMALIZED="$PLATFORM"
if [ "$PLATFORM_NORMALIZED" == "orbbec" ]; then
	PLATFORM_NORMALIZED=persee
fi

if [ "$PLATFORM_NORMALIZED" == "nuc" ]; then
	echo "Building for NUC + Kinect"
elif [ "$PLATFORM_NORMALIZED" == "persee" ]; then
	echo "Building for Persee"
elif [ "$PLATFORM_NORMALIZED" == "persee-plus" ]; then
	echo "Building for Persee Plus"
else
	echo "This make-release doesn't know how to build for $PLATFORM_NORMALIZED"
	exit 1
fi


# Interesting variables
ALERT_WATCH_COMMIT="$1"
VIRTU_ALERT_COMMIT="$2"
VERSION="$3"

VIRTU_ALERT_MIN_VERSION="112a01e0a8261ef6cb673d321b81c27f3f547af9"

# WORKING_DIR is where the piped-out source code is, and where we run the builds.
# After the build, we'll move the binaries out from here

WORKING_DIR="$4"
VERSION_DIR="$WORKING_DIR/versions/$VERSION"

ARCHIVE="$WORKING_DIR/VirtuAlert-$VERSION.tar.gz"

# Hard-coded to the version of AlertWatch for now
PTTH_COMMIT=$(cat ptth_commit.txt)
PTTH_REPO="$HOME/VirtuSense/ptth"

# Functions
function get_build_id()
{
	local EXE="$1"
	readelf -n "$EXE" | grep "Build ID:" | cut -b 15-
}

# Main

if [ -f "$ARCHIVE" ]
then
	# Package exists, skip building it
	exit 0
fi

# If it crashed here, make sure the working dir hasn't got anything important in it,
# and do rm -rf on it.

# rm -rf "$WORKING_DIR"
if [ ! -d "$WORKING_DIR" ]; then
	mkdir "$WORKING_DIR"
fi
mkdir -p "$VERSION_DIR"

# Set up variables for the cache. The version is so I can invalidate the
# cache if I need a new schema or ... something

CACHE_DIR="$HOME/VirtuSense/make_release_cache/v1"

mkdir -p "$CACHE_DIR"

# VirtuAlert

pushd "$VIRTU_ALERT_REPO" > /dev/null || exit

# Just to be safe
VIRTU_ALERT_COMMIT=$(git rev-parse "$VIRTU_ALERT_COMMIT")

if ! git merge-base --is-ancestor "$VIRTU_ALERT_MIN_VERSION" "$VIRTU_ALERT_COMMIT"
then
	echo "AlertWatch $ALERT_WATCH_COMMIT can only be built with a descendant of VirtuAlert $VIRTU_ALERT_MIN_VERSION"
	exit 1
fi

# Pipe out the commit
mkdir "$WORKING_DIR/VirtuAlert"
git archive --format=tar "$VIRTU_ALERT_COMMIT" | tar -x -C "$WORKING_DIR/VirtuAlert"

ALERT_ASSETS_COMMIT=$(git ls-tree "$VIRTU_ALERT_COMMIT" assets | cut -b 15-54)
pushd assets > /dev/null || exit
	echo "Tarpiping assets..."
	git archive --format=tar "$ALERT_ASSETS_COMMIT" | tar -x -C "$WORKING_DIR/VirtuAlert/assets"
popd > /dev/null

# Tarpipe out HDMI-CEC, only on NUC for now

if [ "$PLATFORM_NORMALIZED" == "nuc" ]; then
	HDMI_CEC_COMMIT=$(git ls-tree "$VIRTU_ALERT_COMMIT" modules/HDMI-CEC | cut -b 15-54)
	pushd modules/HDMI-CEC > /dev/null || exit
		echo "Tarpiping modules/HDMI-CEC..."
		git archive --format=tar "$HDMI_CEC_COMMIT" | tar -x -C "$WORKING_DIR/VirtuAlert/modules/HDMI-CEC"
		
		LIBCEC_COMMIT=$(git ls-tree "$HDMI_CEC_COMMIT" libcec | cut -b 15-54)
		P8_PLATFORM_COMMIT=$(git ls-tree "$HDMI_CEC_COMMIT" platform | cut -b 15-54)
		
		pushd libcec > /dev/null || exit
			echo "Tarpiping modules/HDMI-CEC/libcec..."
			git archive --format=tar "$LIBCEC_COMMIT" | tar -x -C "$WORKING_DIR/VirtuAlert/modules/HDMI-CEC/libcec"
		popd > /dev/null
		pushd platform > /dev/null || exit
			echo "Tarpiping modules/HDMI-CEC/platform..."
			git archive --format=tar "$P8_PLATFORM_COMMIT" | tar -x -C "$WORKING_DIR/VirtuAlert/modules/HDMI-CEC/platform"
		popd > /dev/null
	popd > /dev/null
fi

VIRTU_ALERT_CODE_TAR_REL="VirtuAlertCode-$VIRTU_ALERT_COMMIT-$PLATFORM.tar"
DEEP_LEARNING_TAR_REL="DeepLearning-$ALERT_ASSETS_COMMIT-$PLATFORM.tar"

VIRTU_ALERT_CODE_TAR="$CACHE_DIR/$VIRTU_ALERT_CODE_TAR_REL"
DEEP_LEARNING_TAR="$CACHE_DIR/$DEEP_LEARNING_TAR_REL"

if [ -f "$VIRTU_ALERT_CODE_TAR" ]; then
	echo "Using cached file '$VIRTU_ALERT_CODE_TAR'"
else
	(
	cd "$WORKING_DIR/VirtuAlert" || exit
	bash scripts/make_virtu_alert_code.bash "$VIRTU_ALERT_COMMIT"
	mv build_7CCAOYUF/VirtuAlertCode.tar "$VIRTU_ALERT_CODE_TAR"
	)
fi

if [ -f "$DEEP_LEARNING_TAR" ]; then
	echo "Using cached file '$DEEP_LEARNING_TAR'"
else
	(
	cd "$WORKING_DIR/VirtuAlert" || exit
	bash scripts/make_deep_learning.bash
	mv build_765IJ6MU/DeepLearning.tar "$DEEP_LEARNING_TAR"
	)
fi

popd > /dev/null || exit

# AlertWatch

pushd "$ALERT_WATCH_REPO" > /dev/null || exit

# Just to be safe
ALERT_WATCH_COMMIT=$(git rev-parse "$ALERT_WATCH_COMMIT")

# Make sure we're on a version that has make_release_5 support
git merge-base --is-ancestor fd4e66711c9090ce15702fd5350d72ff1c1fbd21 "$ALERT_WATCH_COMMIT"

# Pipe out the commit
mkdir "$WORKING_DIR/AlertWatch"
git archive --format=tar "$ALERT_WATCH_COMMIT" | tar -x -C "$WORKING_DIR/AlertWatch"

ALERT_WATCH_TAR_REL="AlertWatch-$ALERT_WATCH_COMMIT-$PLATFORM.tar"
ALERT_WATCH_TAR="$CACHE_DIR/$ALERT_WATCH_TAR_REL"

if [ -f "$ALERT_WATCH_TAR" ]; then
	echo "Using cached file '$ALERT_WATCH_TAR'"
else
	# Build AlertWatch
	(
	cd "$WORKING_DIR/AlertWatch/AlertWatch" || exit
	bash make_alert_watch.bash "$ALERT_WATCH_COMMIT"
	mv build_GJXXM2NY/AlertWatch.tar "$ALERT_WATCH_TAR"
	)
fi

popd > /dev/null || exit

# PTTH

# Tarpipe out PTTH code
pushd "$PTTH_REPO" > /dev/null || exit
	
	PTTH_COMMIT=$(git rev-parse "$PTTH_COMMIT")
	
	# Make sure we're on a version that has make_release_5 support
	git merge-base --is-ancestor 33334afc2b656dd5ba1fef09ede5606e669e17b1 "$PTTH_COMMIT"
	
	# Pipe out the commit
	mkdir "$WORKING_DIR/ptth"
	git archive --format=tar "$PTTH_COMMIT" | tar -x -C "$WORKING_DIR/ptth"
	
	PTTH_TAR_REL="PTTH-$PTTH_COMMIT-$PLATFORM.tar"
	PTTH_TAR="$CACHE_DIR/$PTTH_TAR_REL"
	
	if [ -f "$PTTH_TAR" ]; then
		echo "Using cached file $PTTH_TAR"
	else
		(
		cd "$WORKING_DIR/ptth" || exit
		bash build_ptth_server.bash
		mv ptth_server_build_BIHWLQXQ/ptth_server.tar "$PTTH_TAR"
		)
	fi
	
popd > /dev/null

# Package everything

pushd "$CACHE_DIR" > /dev/null

	sha512sum \
	"$ALERT_WATCH_TAR_REL" \
	"$PTTH_TAR_REL" \
	"$DEEP_LEARNING_TAR_REL" \
	"$VIRTU_ALERT_CODE_TAR_REL" \
	> "$WORKING_DIR/subpackages.txt"

popd > /dev/null

pushd "$VERSION_DIR" > /dev/null

tar -xf "$ALERT_WATCH_TAR"
tar -xf "$PTTH_TAR"
tar -xf "$DEEP_LEARNING_TAR"
tar -xf "$VIRTU_ALERT_CODE_TAR"

popd > /dev/null

pushd "$WORKING_DIR/AlertWatch/Vitals/" > /dev/null
	mkdir "$VERSION_DIR/VitalWatch"
	cp \
		VitalWatch.py \
		"$VERSION_DIR/VitalWatch/"
popd > /dev/null

pushd "$WORKING_DIR/AlertWatch/AlertWatch/" > /dev/null
	cp configs/products/sensor.json "$VERSION_DIR/watchdog-config-product.json"
popd > /dev/null

# Tar uses the filesystem order when creating tarballs, and filesystem order
# is very not deterministic. So we have to sort the filenames before packing them:

# "find" - List files in a directory, recursively
#          -print0 to use \0 to separate filename, in case any file has a newline in it
# "sort" - Sort the filenames
#          LC_ALL is fixed to the C locale (above) to make the sorting deterministic across 
#          human languages
#          -z to take input with \0 separators from find
# "tar" - Pack the files
#         --mtime sets all the file timestamps to 1970 so that the build time won't
#         break our determinism.
#         -C tells tar which directory to switch to before starting the packing
#         --no-recursion tells tar not to enter directories. This is fine since
#         we're providing the whole filename list ourselves.
#         --null is the same as -z for sort
#         "-T -" tells tar to read filenames from standard input (from sort) instead of
#         traversing the filesystem itself.
#         "cf -" tells tar that we are creating a tar file and sending it back out to 
#         standard output (towards gzip)
# "gzip" - Compress the whole package
#          --rsyncable causes gzip to restart its compression based on a content-based
#          slicing algorithm. This will make it easier to de-duplicate multiple tarballs
#          later if we want to, because each part of the file will not depend on 
#          every byte of the file before it.
#          -n tells gzip not to save the filename, which would break determinism

pushd "$WORKING_DIR" > /dev/null
	if [ -e "$WORKING_DIR/NUC-AWSGreenGrass-Fleet-Setup" ]; then
		mv "$WORKING_DIR/NUC-AWSGreenGrass-Fleet-Setup" "versions/$VERSION"
	fi
	find "versions/$VERSION" -print0 | \
	sort -z | \
	tar --mtime='1970-01-01' -C "$WORKING_DIR" --no-recursion --null -T - -cf - | \
	gzip --rsyncable -n \
	> "$ARCHIVE.temp"
	
	mv "$ARCHIVE.temp" "$ARCHIVE"
	
	echo "$VERSION" > "$VERSION.temp"
	mv "$VERSION.temp" "$VERSION"
popd > /dev/null

# Make the version dir writable again in case we want to delete it or something
chmod -R ug+w "$VERSION_DIR"

#SHA256=$(sha256sum "$ARCHIVE")
