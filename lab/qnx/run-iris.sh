#!/usr/bin/env bash
set -euo pipefail
umask 077

repo=$(cd "$(dirname "$0")/../.." && pwd)
lab=${IRIS_LAB_DIR:-${XDG_STATE_HOME:-$HOME/.local/state}/iris/qnx-lab}
usage() {
    printf '%s\n' 'Usage: run-iris.sh [--prepare | --snapshot | --help]' \
        '  --prepare   Cross-build and install the lab image once (Docker and QNX SDP).' \
        '  no option   Boot the image with a persistent lab disk.' \
        '  --snapshot  Boot the clean base image without retaining changes.' \
        'Set IRIS_LAB_DIR to use a different lab directory.'
}
fail() { printf 'run-iris: %s\n' "$*" >&2; exit 1; }

if [[ $# -gt 1 ]]; then usage >&2; exit 2; fi
mode=${1:-run}
case "$mode" in
    --help|-h) usage; exit 0 ;;
    run|--prepare|--snapshot) ;;
    *) usage >&2; exit 2 ;;
esac

if [[ $mode == --prepare ]]; then
    command -v docker >/dev/null || fail 'Docker is required for --prepare.'
    mkdir -p "$lab"
    lab=$(cd "$lab" && pwd -P)
    mkdir "$lab/.prepare-lock" 2>/dev/null || fail "Preparation already running or lock left at $lab/.prepare-lock."
    stage=
    cleanup_prepare() {
        if [[ -n $stage ]]; then rm -rf "$stage"; fi
        rmdir "$lab/.prepare-lock"
    }
    trap cleanup_prepare EXIT
    trap 'exit 130' INT
    trap 'exit 143' TERM
    [[ ! -e $lab/image && ! -L $lab/image && ! -e $lab/disk.raw && ! -L $lab/disk.raw ]] ||
        fail "Lab already exists at $lab; use another IRIS_LAB_DIR for a new image."
    stage=$(mktemp -d "$lab/.prepare.XXXXXX")
    docker run --rm --pull=never -v "$repo":/workspace -v qnx-home:/root -v "$stage":/images \
        -e IRIS_LAB_AUTOSTART=1 -w /workspace qnx-host bash -ec '
            bash lab/qnx/build-probes.sh /root/qnx800/qnxsdp-env.sh
            targets=build/qnx-direct
            if command -v cmake >/dev/null; then targets=build/qnx; fi
            bash lab/qnx/build-vm.sh /images "$targets"
        '
    images=("$stage"/guest-*/output)
    [[ ${#images[@]} == 1 && -s ${images[0]}/ifs.bin && -s ${images[0]}/disk-qemu ]] ||
        fail 'QNX build did not produce exactly one bootable image.'
    mkdir "$stage/image"
    mv "${images[0]}/ifs.bin" "${images[0]}/disk-qemu" "$stage/image/"
    mv "$stage/image" "$lab/image"
    printf 'Image ready at %s/image. Run lab/qnx/run-iris.sh to boot.\n' "$lab"
    exit 0
fi

[[ -s $lab/image/ifs.bin && -s $lab/image/disk-qemu ]] || fail "No image at $lab/image. Run lab/qnx/run-iris.sh --prepare first."
command -v qemu-system-x86_64 >/dev/null || fail 'qemu-system-x86_64 is required (on macOS: brew install qemu).'
command -v expect >/dev/null || fail 'Expect is required to bootstrap the QNX serial console.'
[[ -t 0 && -t 1 ]] || fail 'Run this launcher in an interactive terminal.'
lab=$(cd "$lab" && pwd -P)
opts=()
disk=$lab/image/disk-qemu
if [[ $mode == --snapshot ]]; then
    opts=(-snapshot)
    printf 'IRIS lab: clean snapshot (changes are discarded).\n'
else
    disk=$lab/disk.raw
    if [[ ! -e $disk && ! -L $disk ]]; then
        temporary=$(mktemp "$lab/.disk.XXXXXX")
        trap 'rm -f "$temporary"' EXIT
        cp "$lab/image/disk-qemu" "$temporary"
        # Publish atomically without overwriting a disk created by another launcher.
        ln "$temporary" "$disk" 2>/dev/null || [[ -s $disk ]]
        rm -f "$temporary"
        trap - EXIT
    fi
    [[ -f $disk && ! -L $disk && -s $disk ]] || fail "Invalid lab disk: $disk"
    printf 'IRIS lab: persistent disk %s\n' "$disk"
fi

# QEMU's comma-separated drive options escape a literal comma as two commas.
exec expect "$repo/lab/qnx/boot-console.exp" qemu-system-x86_64 -accel tcg -machine pc -cpu max -m 1024 -smp 2 \
    -kernel "$lab/image/ifs.bin" -drive "file=${disk//,/,,},format=raw,if=ide" \
    -nic none -display none -monitor none -serial mon:stdio -no-reboot ${opts[@]+"${opts[@]}"}
