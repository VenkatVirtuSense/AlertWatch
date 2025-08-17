#!/usr/bin/env bash
# Usage: bash flip-symlink-2.bash "v2020-09Sep-08-93f3f184"
# Atomically flips the symlink so VirtuAlert will use the given version

# Unofficial "strict mode" for Bash
set -euo pipefail
IFS=$'\n\t'

cd /home/ubuntu/VirtuSense/VirtuAlert/
exec installed-version/AlertWatch/flip-symlink-2.bash "versions/$1"
