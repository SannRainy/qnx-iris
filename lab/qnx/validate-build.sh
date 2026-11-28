#!/usr/bin/env bash
# Exercise the CMake build from a Linux host with native development packages and QNX SDP.
set -eo pipefail
cd "$(dirname "$0")/../.."
mkdir -p build/qnx-validation
report=$(mktemp -d build/qnx-validation/cmake-XXXXXX)
echo "Build evidence: $report"
exec > >(tee "$report/build.log") 2>&1

cmake --version
cmake -S . -B build/host-linux -DIRIS_PLATFORM=posix -DIRIS_BUILD_TESTS=ON
cmake --build build/host-linux
ctest --test-dir build/host-linux --output-on-failure

source "${1:-/root/qnx800/qnxsdp-env.sh}"
bash lab/qnx/build-probes.sh
qsc=$(command -v qnxsoftwarecenter_clt || find /root /opt -name qnxsoftwarecenter_clt -type f -print -quit)
if [[ -n $qsc ]]; then
    "$qsc" -destination "${QNX_TARGET%/target/qnx}" -listInstalled > "$report/packages.txt"
    echo "SDP package inventory: $report/packages.txt"
else
    echo "QNX Software Center CLI unavailable; inspect installed package metadata."
fi
