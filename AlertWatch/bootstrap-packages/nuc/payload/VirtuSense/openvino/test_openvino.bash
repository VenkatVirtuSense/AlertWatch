#!/usr/bin/env bash

# Run with `-m bvlc_googlenet.xml` and `-d CPU` or `-d GPU` to benchmark
# the CPU or GPU for 60 seconds

set -euo pipefail

export LD_LIBRARY_PATH=\
/opt/intel/openvino_2021/inference_engine/lib/intel64/:\
/opt/intel/openvino_2021/deployment_tools/ngraph/lib/

exec ./benchmark_app "$@"
