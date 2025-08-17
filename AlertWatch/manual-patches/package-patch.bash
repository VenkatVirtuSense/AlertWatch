#!/usr/bin/env bash
# Use: bash package-patch.bash patch-dir

set -euo pipefail
IFS=$'\n\t'

shellcheck "$0"

TARBALL="$1.tar.gz.temp"

tar -czf "$TARBALL" "$1/"

HASH=$(sha256sum "$TARBALL" | cut -b -8)

mv "$TARBALL" "$1-$HASH.tar.gz"
