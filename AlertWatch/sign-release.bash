#!/usr/bin/env bash
# Usage: bash sign-release.bash /media/ubuntu/VST_SD/alert-release.../VirtuAlert-v2020-...tar.gz
# Signs a release with your secret key. If a signature already exists,
# it's silently deleted.

# Run from your AlertWatch repo where this script is.

set -euo pipefail
IFS=$'\n\t'

shellcheck "$0"

TARBALL="$1"

export LD_LIBRARY_PATH=~/eclipse-workspace/VirtuAlertOrbbec/assets/arm

cat signature-placeholder.txt <(build/AlertWatch sign-file release-signing-key.secret "$TARBALL") > "$TARBALL.sig"
