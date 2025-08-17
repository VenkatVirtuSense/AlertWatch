#!/usr/bin/env bash
# Usage: installed-version/AlertWatch/AlertWatch

# Launcher script for AlertWatch for humans and machines alike
# Abstracts over the guesswork of which `LD_LIBRARY_PATH` is correct for
# which version.
# 
# In releases, this launcher script will be named just "AlertWatch", so it's
# compatible with other scripts and stuff

set -euo pipefail
IFS=$'\n\t'

export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:installed-version/Alert

# Shellcheck doesn't like this part, but it's always worked for me
exec installed-version/AlertWatch/AlertWatch-binary "$@"
