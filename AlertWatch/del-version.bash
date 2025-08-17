#!/usr/bin/env bash

# Usage: bash del-version.bash versions/v2020-whatever
# Can be run from any directory. Deletes an installed version of VirtuAlert.

set -euo pipefail
IFS=$'\n\t'

chmod -R u+w "$1"
rm -rf "$1"
