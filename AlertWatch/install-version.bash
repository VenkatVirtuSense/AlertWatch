#!/usr/bin/env bash

# Usage: bash install-version.bash /somewhere/Virtualert-vwhatever.tar.gz
# Can be run from any directory. Installs an update manually but does not flip
# to it.

set -euo pipefail
IFS=$'\n\t'

cd ~/VirtuSense/VirtuAlert

TARBALL="$1"
tar --delay-directory-restore -xf "$TARBALL" versions/
