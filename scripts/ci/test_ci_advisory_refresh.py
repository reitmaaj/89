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
        self.db = self.directory / "fixture.db"
        self.cache = self.directory / "cve-bin-tool"
        self.cache.mkdir()
        self.candidate = self.cache / "cve.db"
        with sqlite3.connect(self.db) as con:
            con.execute("CREATE TABLE cve_severity(data_source TEXT)")
            con.executemany("INSERT INTO cve_severity VALUES (?)",
                            [(s,) for s in REQUIRED_SOURCES])
            con.execute("CREATE TABLE cve_range(id INTEGER)")
            con.execute("INSERT INTO cve_range VALUES (1)")

    def refresh(self, status_script, key=None, max_age=86400):
        for name, script in (("timeout", status_script), ("sleep", "exit 0")):
            p = self.directory / name
            p.write_text("#!/bin/sh\n" + ("cp -p \"$FIXTURE\" \"$CANDIDATE\"\n" if name == "timeout" else "") + script + "\n")
            p.chmod(0o755)
        env = dict(os.environ, PATH=str(self.directory) + os.pathsep + os.environ["PATH"],
                   ATTEMPT=str(self.directory / "attempt"), FIXTURE=str(self.db), CANDIDATE=str(self.candidate))
        env.pop("NVD_API_KEY", None)
        env.pop("nvd_api_key", None)
        if key is not None:
            env["NVD_API_KEY"] = key
        root = Path(__file__).resolve().parents[2]
        return subprocess.run(["bash", "scripts/ci/refresh_advisory_db.sh", str(self.candidate), str(max_age)],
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

    def test_key_uses_mirror_then_api(self):
        result = self.refresh(
            'case "$*" in *json-mirror) [ -z "${NVD_API_KEY:-}" ] || exit 9; touch "$ATTEMPT"; exit 1 ;; '
            '*api2) [ -f "$ATTEMPT" ] && [ "$NVD_API_KEY" = test-key ] || exit 9; exit 24 ;; esac',
            key="test-key")
        self.assertEqual(result.returncode, 0)
        self.assertIn("attempt 1 using json-mirror", result.stdout)
        self.assertIn("attempt 2 using api2", result.stdout)
        self.assertNotIn("test-key", result.stdout + result.stderr)

    def test_no_key_uses_mirror(self):
        result = self.refresh('case "$*" in *json-mirror) exit 24 ;; *) exit 9 ;; esac')
        self.assertEqual(result.returncode, 0)
        self.assertNotIn("using api2", result.stdout)

    def test_refresh_respects_requested_freshness(self):
        stamp = time.time() - 13 * 3600
        os.utime(self.db, (stamp, stamp))
        self.assertNotEqual(self.refresh("exit 24", max_age=12 * 3600).returncode, 0)

    def test_missing_feed_not_accepted(self):
        with sqlite3.connect(self.db) as con:
            con.execute("DELETE FROM cve_severity WHERE data_source = 'NVD'")
        self.assertNotEqual(self.refresh("exit 24").returncode, 0)

    def test_partial_database_removed_but_raw_nvd_preserved(self):
        raw = self.cache / "nvdcve-1.1-2026.json.gz"
        raw.write_bytes(b"checkpoint")
        (self.cache / "osv").mkdir()
        (self.cache / "osv" / "partial.json").write_text("{}")
        result = self.refresh("exit 1")
        self.assertNotEqual(result.returncode, 0)
        self.assertFalse(self.candidate.exists())
        self.assertFalse((self.cache / "osv").exists())
        self.assertEqual(raw.read_bytes(), b"checkpoint")
