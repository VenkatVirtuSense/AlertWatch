#!/usr/bin/env bash

set -euo pipefail

VENV="venv"

chmod -R u+w "$VENV" || true
rm -rf "$VENV" || true

python3 -m venv --copies "$VENV"
sed -i '43s/.*/VIRTUAL_ENV="$(cd "$(dirname "$(dirname "${BASH_SOURCE[0]}" )")" \&\& pwd)"/' "$VENV/bin/activate"
sed -i '1s/.*/#!\/usr\/bin\/env python/' $VENV/bin/pip*
