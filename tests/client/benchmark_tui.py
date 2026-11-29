"""Boot an isolated QNX image and measure TUI render, serial input, and idle CPU."""

import argparse
import errno
import fcntl
import json
import os
from pathlib import Path
import pty
from random import Random
import re
import select
from statistics import median
import struct
import subprocess
import termios
from time import monotonic, perf_counter_ns, sleep

from benchmark import seed
from integration import INCIDENT, VT100


ROWS, COLS = 30, 120
WARMUPS, SAMPLES, IDLE_SECONDS = 5, 60, 15


def summary(samples):
    ordered = sorted(samples)
    return {
        "count": len(samples),
        "p50_ms": median(samples) / 1e6,
        "p95_ms": ordered[(95 * len(samples) + 99) // 100 - 1] / 1e6,
        "max_ms": ordered[-1] / 1e6,
        "samples_ns": samples,
    }


def measure(image, log):
    command = ["qemu-system-x86_64", "-accel", "tcg", "-machine", "pc", "-cpu", "max",
               "-m", "1024", "-smp", "2", "-kernel", str(image / "ifs.bin"),
               "-drive", f"file={image / 'disk-qemu'},format=raw,if=ide,snapshot=on",
               "-nic", "none", "-display", "none", "-monitor", "none", "-serial", "stdio", "-no-reboot"]
    master, slave = pty.openpty()
    try:
        fcntl.ioctl(slave, termios.TIOCSWINSZ, struct.pack("HHHH", ROWS, COLS, 0, 0))
        proc = subprocess.Popen(command, stdin=slave, stdout=slave, stderr=slave)
    except BaseException:
        os.close(master)
        raise
    finally:
        os.close(slave)
    raw = bytearray()
    screen = None

    def send(data):
        if os.write(master, data) != len(data):
            raise RuntimeError("short serial write")

    def read(timeout):
        if select.select([master], [], [], timeout)[0]:
            try:
                chunk = os.read(master, 65536)
            except OSError as exc:
                if exc.errno != errno.EIO:
                    raise
                chunk = b""
            if not chunk:
                raise RuntimeError("QEMU console closed")
            raw.extend(chunk)
            log.write(chunk)
            if screen is not None:
                screen.feed(chunk)

    def until(label, check, timeout=8):
        deadline = monotonic() + timeout
        while not check():
            remaining = deadline - monotonic()
            if remaining <= 0:
                raise RuntimeError(f"timeout waiting for {label}\n{screen.text() if screen else raw[-2048:]}")
            read(remaining)

    def visible(text, row=None):
        return text in (screen.text() if row is None else "".join(screen.cells[row]))

    try:
        until("QNX boot", lambda: b"QNX noname" in raw, 90)
        send(b"\r")
        send(b"export PATH=/data/iris:$PATH LD_LIBRARY_PATH=/data/iris/lib:$LD_LIBRARY_PATH "
             b"TERM=qansi LINES=30 COLUMNS=120; stty -ixon -ixoff; unset NO_COLOR; uname -a; "
             b"iris-analyzerd --data-dir /data/iris-bench --db /data/iris/benchmark.sqlite "
             b">/tmp/iris-bench-daemon.log 2>&1 & daemon=$!; "
             b"for i in 1 2 3 4 5; do irisctl status --json | grep -q '\"state\":\"ready\"' && break; sleep 1; done; "
             b"irisctl status --json; printf 'BENCH_%s\\n' ready\r")
        until("daemon ready", lambda: b"BENCH_ready" in raw)
        if b'"incidents":1,"state":"ready"' not in raw:
            raise RuntimeError("fixture service did not come up; see serial log")
        screen = VT100(ROWS, COLS)
        send(b"before=$(stty -g); IRIS_TUI_PROFILE=1 iris; rc=$?; "
             b"test \"$before\" = \"$(stty -g)\" && printf 'BENCH_EXIT=%s\\n' \"$rc\"\r")
        until("overview menu", lambda: visible("[Enter] Browse incidents"))
        send(b"\r")
        until("fixture incident", lambda: visible(f"> {INCIDENT}"))
        send(b"\r")
        until("timeline first row", lambda: visible("Row 1/32 | More pages", ROWS - 3) and visible("EVENT INSPECTOR"))

        random = Random(42)
        samples = []
        for i in range(WARMUPS + SAMPLES):
            # Sample different phases of the frame limiter, rather than always pressing immediately after a paint.
            sleep(random.uniform(0, 0.100))
            started = perf_counter_ns()
            send(b"]" if i % 2 == 0 else b"[")
            expected = 2 if i % 2 == 0 else 1
            until(f"selected row {expected}", lambda: visible(f"Row {expected}/32 | More pages", ROWS - 3))
            if i >= WARMUPS:
                samples.append(perf_counter_ns() - started)

        deadline = monotonic() + IDLE_SECONDS
        while monotonic() < deadline:
            read(max(0, deadline - monotonic()))
        send(b"q")
        until("profile and restored terminal", lambda: b"BENCH_EXIT=0" in raw and b"IRIS_TUI_PROFILE {" in raw)
        profile = json.loads(re.search(rb"IRIS_TUI_PROFILE (\{[^\r\n]+\})", raw).group(1))
        render = profile["render_ns"][-SAMPLES:]
        if len(render) != SAMPLES or profile["idle_ns"] < (IDLE_SECONDS - 1) * 1e9 or profile["idle_cpu_us"] < 0:
            raise RuntimeError(f"incomplete guest measurements: {profile}")
        send(b"kill -TERM \"$daemon\"; wait \"$daemon\"; sync; shutdown\r")
        if proc.wait(timeout=20):
            raise RuntimeError("QEMU did not shut down cleanly")
        return {
            "rows": ROWS, "columns": COLS, "events": 1_000_000, "warmups": WARMUPS,
            "render": summary(render), "input": summary(samples),
            "idle": {"wall_ns": profile["idle_ns"], "cpu_us": profile["idle_cpu_us"],
                     "percent_one_vcpu": 1e5 * profile["idle_cpu_us"] / profile["idle_ns"]},
        }
    finally:
        if proc.poll() is None:
            proc.terminate()
            try:
                proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait()
        os.close(master)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--seed", type=Path, help="create the synthetic SQLite database for the image")
    mode.add_argument("--image", type=Path, help="QNX build output directory with ifs.bin and disk-qemu")
    parser.add_argument("--log", type=Path, help="serial transcript (required with --image)")
    args = parser.parse_args()
    if args.seed:
        if args.seed.exists():
            parser.error("seed destination must not exist")
        seed(args.seed)
    else:
        if not args.log:
            parser.error("--image requires --log")
        with args.log.open("wb") as log:
            print(json.dumps(measure(args.image.resolve(strict=True), log), indent=2))


if __name__ == "__main__":
    main()
