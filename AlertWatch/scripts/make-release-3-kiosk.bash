#!/usr/bin/env bash

# Not for human use.
# Humans should use scripts/make-release-2-kiosk.bash.

# Copied from make-release-3.bash

# Usage: bash scripts/make-release-3.bash e0c1101a v2022-12Dec-06-e0c1101a ~/VirtuSense/alert-releases/whatever

# The working dir will be rm -rf'ed and recreated

# Unofficial "strict mode" for Bash
set -euo pipefail
IFS=$'\n\t'

# Fail if there's any warnings from the linter about this script
shellcheck "$0"

# Set some environment variables for determinism
export LC_ALL="C.UTF-8"

ALERT_WATCH_COMMIT="$1"
VERSION="$2"
WORKING_DIR="$3"

VERSION_DIR="$WORKING_DIR/versions/$VERSION"
ARCHIVE="$WORKING_DIR/AlertWatchKiosk-$VERSION.tar.gz"

# Hard-coded to the version of AlertWatch for now
PTTH_COMMIT=$(cat ptth_commit.txt)
PTTH_REPO="$HOME/VirtuSense/ptth"

if [ -f "$ARCHIVE" ]
then
	# Package exists, skip building it
	exit 0
fi

# If it crashed here, make sure the working dir hasn't got anything important in it,
# and do rm -rf on it.

rm -rf "$WORKING_DIR"
mkdir -p "$WORKING_DIR"
mkdir -p "$VERSION_DIR"

# Set up variables for the cache. The version is so I can invalidate the
# cache if I need a new schema or ... something

CACHE_DIR="$HOME/VirtuSense/make_release_cache/v1"

mkdir -p "$CACHE_DIR"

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
> "$WORKING_DIR/subpackages.txt"

popd > /dev/null

pushd "$VERSION_DIR" > /dev/null

tar -xf "$ALERT_WATCH_TAR"
tar -xf "$PTTH_TAR"

popd > /dev/null

pushd "$WORKING_DIR/AlertWatch/AlertWatch/" > /dev/null
	cp configs/products/kiosk.json "$VERSION_DIR/watchdog-config-product.json"
popd > /dev/null

chmod -R a-w "$VERSION_DIR"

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
chmod -R a+w "$VERSION_DIR"
