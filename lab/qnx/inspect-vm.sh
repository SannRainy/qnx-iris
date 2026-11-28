#!/usr/bin/env bash
# Inspect the Linux build host for an existing QEMU guest.
set -eo pipefail
cd "$(dirname "$0")/../.."
mkdir -p build/qnx-validation
log=$(mktemp build/qnx-validation/vm-inventory-XXXXXX)
{
    if [[ -z ${QNX_TARGET:-} ]]; then
        source "${1:-/root/qnx800/qnxsdp-env.sh}"
    fi
    for tool in mkqnximage qemu-system-x86_64; do
        command -v "$tool" || echo "$tool absent from container PATH"
    done
    echo "Candidate disk images and boot files:"
    find /root /opt "$PWD" -type f \( -name '*.qcow2' -o -name 'disk-qemu*' \
        -o -name '*.vmdk' -o -name 'ifs-x86_64*' \) -print
} 2>&1 | tee "$log"
echo "Inventory saved to $log"
