import os
from pathlib import Path
import sqlite3
import subprocess
import tempfile
import time
import unittest

from verify_advisory_db import REQUIRED_SOURCES, verify


class AdvisoryRefreshTest(unittest.TestCase):
    def setUp(self):
        self.work = tempfile.TemporaryDirectory()
        self.addCleanup(self.work.cleanup)
        self.directory = Path(self.work.name)
        self.db = self.directory / "cve.db"
        with sqlite3.connect(self.db) as con:
            con.execute("CREATE TABLE cve_severity(data_source TEXT)")
            con.executemany("INSERT INTO cve_severity VALUES (?)",
                            [(s,) for s in REQUIRED_SOURCES])
            con.execute("CREATE TABLE cve_range(id INTEGER)")
            con.execute("INSERT INTO cve_range VALUES (1)")

    def refresh(self, status_script):
        for name, script in (("timeout", status_script), ("sleep", "exit 0")):
            p = self.directory / name
            p.write_text("#!/bin/sh\n" + script + "\n")
            p.chmod(0o755)
        env = dict(os.environ, PATH=str(self.directory) + os.pathsep + os.environ["PATH"],
                   ATTEMPT=str(self.directory / "attempt"))
        root = Path(__file__).resolve().parents[2]
        return subprocess.run(["bash", "scripts/ci/refresh_advisory_db.sh", str(self.db)],
                              cwd=root, env=env, capture_output=True, text=True)

    def test_completed_refresh(self):
        self.assertEqual(self.refresh("exit 24").returncode, 0)

    def test_failure_does_not_accept_even_valid_old_database(self):
        self.assertNotEqual(self.refresh("exit 1").returncode, 0)

    def test_retry(self):
        result = self.refresh('if [ -f "$ATTEMPT" ]; then exit 24; fi; touch "$ATTEMPT"; exit 1')
        self.assertEqual(result.returncode, 0)
        self.assertIn("attempt 1 failed", result.stdout)

    def test_prewarm_freshness_is_stricter(self):
        stamp = time.time() - 13 * 3600
        os.utime(self.db, (stamp, stamp))
        verify(self.db)
        with self.assertRaises(ValueError):
            verify(self.db, max_age=12 * 3600)
        with self.assertRaises(ValueError):
            verify(self.db, max_age=25 * 3600)
