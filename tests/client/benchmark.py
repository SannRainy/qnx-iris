"""Optional offline CLI benchmark: python3 tests/client/benchmark.py PATH_TO_IRISCTL."""

import argparse
from contextlib import closing
import json
from pathlib import Path
import sqlite3
from statistics import median
import subprocess
from tempfile import TemporaryDirectory
from time import perf_counter_ns


INCIDENT = "incident-000001"
EVENTS = 1_000_000
LIMIT = 64
WARMUPS = 5
SAMPLES = 40

# Keep the v1 schema and indexes in sync with src/core/store.cpp.
SCHEMA = """
PRAGMA page_size=4096;
PRAGMA max_page_count=65536;
PRAGMA foreign_keys=ON;
CREATE TABLE incidents(id TEXT PRIMARY KEY, sha256 TEXT NOT NULL, manifest TEXT NOT NULL,
  artifact_path TEXT NOT NULL, parser_version INTEGER NOT NULL, revision INTEGER NOT NULL);
CREATE TABLE events(incident TEXT NOT NULL REFERENCES incidents(id), record_index INTEGER NOT NULL,
  ts_ns INTEGER, cpu INTEGER NOT NULL, type TEXT NOT NULL, state TEXT, pid INTEGER, tid INTEGER,
  process_instance INTEGER, thread_instance INTEGER, native_key INTEGER, correlation TEXT,
  native_header INTEGER NOT NULL, low_cycles INTEGER NOT NULL, PRIMARY KEY(incident,record_index));
CREATE INDEX events_by_time ON events(incident,ts_ns,record_index);
CREATE TABLE evidence(incident TEXT NOT NULL, source INTEGER NOT NULL, endpoint INTEGER, kind TEXT NOT NULL,
  value TEXT NOT NULL, algorithm_version INTEGER NOT NULL,
  FOREIGN KEY(incident,source) REFERENCES events(incident,record_index),
  FOREIGN KEY(incident,endpoint) REFERENCES events(incident,record_index));
CREATE INDEX evidence_by_source ON evidence(incident,source,kind);
PRAGMA user_version=1;
"""


def seed(path):
    with closing(sqlite3.connect(path)) as db, db:
        db.executescript(SCHEMA)
        db.execute("INSERT INTO incidents VALUES (?, ?, ?, ?, 1, 1)",
                   (INCIDENT, "ab" * 32, json.dumps({"incident_id": INCIDENT}), "synthetic.kev"))
        db.execute("""
            WITH RECURSIVE seq(n) AS (VALUES(0) UNION ALL SELECT n+1 FROM seq WHERE n+1<?)
            INSERT INTO events
            SELECT ?, n, n*1000, n%8,
              CASE n%10 WHEN 0 THEN 'IPC_SEND' WHEN 1 THEN 'IPC_RECEIVE' ELSE 'THREAD_STATE' END,
              CASE WHEN n%10=2 THEN 'RUNNING' WHEN n%10>2 THEN 'READY' END,
              100+n%32, 1+n%4, 100+n%32, 1+n%4, NULL, NULL, 42, n
            FROM seq
            """, (EVENTS, INCIDENT))
        db.execute("""
            INSERT INTO evidence
            SELECT incident, record_index, record_index+1,
              CASE type WHEN 'IPC_SEND' THEN 'ipc_request' ELSE 'schedule' END,
              CASE type WHEN 'IPC_SEND' THEN 'matched' ELSE 'RUNNING' END, 1
            FROM events WHERE record_index%10 IN (0,2)
            """)
        events = db.execute("SELECT count(*) FROM events").fetchone()[0]
        evidence = db.execute("SELECT count(*) FROM evidence").fetchone()[0]
        if (events, evidence) != (EVENTS, EVENTS // 5):
            raise RuntimeError(f"unexpected fixture counts: {events} events, {evidence} evidence")
    print(f"{events:,} events, {evidence:,} evidence rows; SQLite v1 schema; "
          f"{path.stat().st_size / 2**20:.2f} MiB database", flush=True)


def benchmark(command, first_seq):
    samples = []
    for i in range(WARMUPS + SAMPLES):
        start = perf_counter_ns()
        result = subprocess.run(command, stdin=subprocess.DEVNULL, capture_output=True, timeout=5)
        elapsed_ms = (perf_counter_ns() - start) / 1_000_000
        if result.returncode != 0:
            raise RuntimeError(f"{command}: exit {result.returncode}: {result.stderr!r}")
        page = json.loads(result.stdout)
        rows = page["rows"]
        if (len(rows) != LIMIT or rows[0]["seq"] != first_seq
                or rows[0]["endpoint"] != first_seq + 1
                or page["next"] != {"after_ts": rows[-1]["ts_ns"], "after_seq": rows[-1]["seq"]}):
            raise RuntimeError(f"{command}: unexpected page")
        if i >= WARMUPS:
            samples.append(elapsed_ms)
    # Nearest rank: the 38th smallest observation for 40 samples.
    p95 = sorted(samples)[(95 * len(samples) + 99) // 100 - 1]
    return median(samples), p95, max(samples)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("irisctl", type=Path)
    binary = parser.parse_args().irisctl.resolve(strict=True)
    deep = ["--from", "900000000", "--to", "909999999"]
    cases = (
        ("Loose timeline", "timeline", [], 2),
        ("Deep timeline", "timeline", deep, 900002),
        ("Deep timeline + cursor", "timeline",
         deep + ["--after-ts", "899999000", "--after-seq", "899999"], 900002),
        ("Deep IPC events", "ipc", deep, 900000),
    )
    with TemporaryDirectory(prefix="iris-benchmark-") as directory:
        path = Path(directory) / "analysis.db"
        seed(path)
        print(f"Whole CLI process, {WARMUPS} warmups + {SAMPLES} samples per case; "
              f"{LIMIT} rows per page", flush=True)
        for label, query, options, first_seq in cases:
            args = [query, INCIDENT, "--limit", str(LIMIT), *options]
            p50, p95, maximum = benchmark([str(binary), "--db", str(path), *args], first_seq)
            print(f"{label:24} p50 {p50:7.2f} ms  p95 {p95:7.2f} ms  max {maximum:7.2f} ms",
                  flush=True)


if __name__ == "__main__":
    main()
