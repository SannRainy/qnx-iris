"""Exercise recorder publication and failure paths without the QNX kernel."""
import hashlib
import json
import os
from pathlib import Path
import signal
import subprocess
import sys
import tempfile
import time
import unittest


RECORDER = Path(sys.argv.pop(1)).resolve()
FIXTURE = Path(__file__).resolve().parents[1] / "fixtures/qnx-x86_64/platform-smoke.kev"


class RecorderTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.spool = self.root / "spool"
        self.log = self.root / "service.log"
        self.logger = self.root / "fake-collector"
        self.logger.write_text(f"""#!{sys.executable}
import os, signal, sys
from pathlib import Path
path = Path(sys.argv[sys.argv.index('-f') + 1])
def finish(*args):
    path.write_bytes(Path(os.environ['IRIS_TEST_FIXTURE']).read_bytes())
    sys.exit(0)
signal.signal(signal.SIGINT, finish)
path.write_bytes(b'ready')
while True:
    signal.pause()
""")
        self.logger.chmod(0o700)

    def start(self, *args):
        output = self.log.open("wb")
        self.addCleanup(output.close)
        self.process = subprocess.Popen(
            [RECORDER, "--spool", self.spool, "--tracelogger", self.logger,
             "--post-seconds", "0", "--quota-mib", "1", *args],
            env={**os.environ, "IRIS_TEST_FIXTURE": str(FIXTURE)},
            stdout=output, stderr=output)
        self.addCleanup(self.stop)

    def stop(self):
        if self.process.poll() is None:
            self.process.terminate()
            self.process.wait(timeout=8)

    def wait(self, condition):
        end = time.monotonic() + 8
        while time.monotonic() < end:
            if condition():
                return
            if self.process.poll() is not None:
                break
            time.sleep(0.02)
        self.fail(self.log.read_text())

    def logged(self, text):
        self.wait(lambda: text in self.log.read_text())

    def test_normal_child_manual_capture_retry_and_rearm(self):
        self.start("--", "/bin/sh", "-c", "exit 7")
        self.logged("exit_code=7")
        self.assertFalse(list(self.spool.glob("incident-*")))
        stage, = self.spool.glob(".stage-*")
        obstruction = stage / "manifest.tmp"
        obstruction.mkdir()
        self.process.send_signal(signal.SIGUSR1)
        self.logged("export_attempt=1")
        self.assertFalse(list(self.spool.glob("incident-*")))
        obstruction.rmdir()
        self.wait(lambda: self.log.read_text().count("state=Armed") == 2)
        self.process.send_signal(signal.SIGUSR1)
        self.wait(lambda: self.log.read_text().count("sealed=true") == 2)
        self.stop()
        self.assertEqual(self.process.returncode, 0)
        captures = [json.loads(p.read_text()) for p in self.spool.glob("incident-*/manifest.json")]
        self.assertEqual(len(captures), 2)
        self.assertEqual(sum(c["previous_stop_requested_ns"] is None for c in captures), 1)
        for capture in captures:
            self.assertIsNone(capture["child_exit"])
            self.assertEqual(capture["manual_signals"], 1)
            data = (self.spool / capture["incident_id"] / "trace.kev").read_bytes()
            self.assertEqual(data, FIXTURE.read_bytes())
            self.assertEqual(hashlib.sha256(data).hexdigest(), capture["sha256"])

    def test_single_owner_and_overlapping_triggers(self):
        self.start("--post-seconds", "1", "--", "/bin/sh", "-c",
                   "sleep 0.35; kill -KILL $$")
        self.logged("state=Armed")
        other = subprocess.run([RECORDER, "--spool", self.root / "other"],
                               capture_output=True, text=True, timeout=2)
        self.assertNotEqual(other.returncode, 0)
        self.assertIn("ownership", other.stderr)
        self.process.send_signal(signal.SIGUSR1)
        self.logged("sealed=true")
        manifest, = self.spool.glob("incident-*/manifest.json")
        capture = json.loads(manifest.read_text())
        self.assertEqual(capture["child_exit"]["signal"], signal.SIGKILL)
        self.assertEqual(capture["manual_signals"], 1)
        self.assertGreaterEqual(int(capture["stop_requested_ns"]) - int(capture["trigger_ns"]),
                                990_000_000)

    def test_persistent_export_error_preserves_unpublished_capture(self):
        self.start()
        self.logged("state=Armed")
        stage, = self.spool.glob(".stage-*")
        (stage / "manifest.tmp").mkdir()
        self.process.send_signal(signal.SIGUSR1)
        self.logged("export_attempt=3")
        self.logged("missed_triggers=1")
        self.assertFalse(list(self.spool.glob("incident-*")))
        self.assertEqual((stage / "trace.kev").read_bytes(), FIXTURE.read_bytes())

    def test_crash_evidence(self):
        self.start("--", "/bin/sh", "-c", "kill -TERM $$")
        self.logged("sealed=true")
        manifest, = self.spool.glob("incident-*/manifest.json")
        c = json.loads(manifest.read_text())
        self.assertEqual(c["child_exit"]["signal"], signal.SIGTERM)
        self.assertEqual(c["manual_signals"], 0)

    def test_quota_allows_workload_and_recovery(self):
        self.spool.mkdir()
        held = self.spool / "held"
        held.write_bytes(bytes(1024 * 1024))
        self.start("--", "/bin/sh", "-c", "exit 0")
        self.logged("kind=normal_exit")
        self.process.send_signal(signal.SIGUSR1)
        self.logged("missed_triggers=1")
        self.assertFalse(list(self.spool.glob(".stage-*")))
        held.unlink()
        self.logged("state=Armed")
        self.process.send_signal(signal.SIGUSR1)
        self.logged("sealed=true")
        manifest, = self.spool.glob("incident-*/manifest.json")
        self.assertEqual(json.loads(manifest.read_text())["missed_triggers_total"], 1)


if __name__ == "__main__":
    unittest.main()
