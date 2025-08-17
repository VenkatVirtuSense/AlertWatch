echo $PWD
export LD_LIBRARY_PATH=$PWD
#echo $LD_LIBRARY_PATH

set -euo pipefail

stat "$1"

echo "configure_remote $1"

./flirc_util wait
./flirc_util format
./flirc_util wait
./flirc_util loadconfig "$1"
