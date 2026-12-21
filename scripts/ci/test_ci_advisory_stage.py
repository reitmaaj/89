import datetime as dt
import gzip
import json
from pathlib import Path
import tempfile
import unittest

from advisory_stage import (PIN, SOURCES, digest, read_stage, validate_metadata,
                            validate_payload)


class AdvisoryStageTest(unittest.TestCase):
    def metadata(self):
        now = dt.datetime(2026, 12, 21, 12, tzinfo=dt.timezone.utc)
        data = {f"https://mirror.cveb.in/nvd/json/cve/2.0/nvdcve-2.0-{year}.json.":
                {"sha256": "a" * 64, "lastModifiedDate": now.isoformat()}
                for year in range(2002, now.year + 1)}
        return now, data

    def test_complete_metadata(self):
        now, data = self.metadata()
        self.assertEqual(validate_metadata(data, now), set(range(2002, 2027)))

    def test_empty_and_missing_annual_files(self):
        now, data = self.metadata()
        with self.assertRaises(ValueError):
            validate_metadata({}, now)
        data.pop(next(iter(data)))
        with self.assertRaises(ValueError):
            validate_metadata(data, now)

    def test_stale_and_invalid_checksum(self):
        now, data = self.metadata()
        current = list(data)[-1]
        data[current]["lastModifiedDate"] = (now - dt.timedelta(days=2)).isoformat()
        with self.assertRaises(ValueError):
            validate_metadata(data, now)
        data[current]["lastModifiedDate"] = now.isoformat()
        data[current]["sha256"] = ""
        with self.assertRaises(ValueError):
            validate_metadata(data, now)

    def test_mandatory_feeds_require_both_tables(self):
        for name in ("NVD", "OSV", "GAD", "REDHAT"):
            with self.assertRaises(ValueError):
                validate_payload(name, ([{"ID": "fixture"}], []))

    def test_checkpoint_integrity_and_age(self):
        with tempfile.TemporaryDirectory() as work:
            stage = Path(work)
            data = stage / "payload.json.gz"
            with gzip.open(data, "wt") as stream:
                json.dump([[{"ID": "fixture"}], [{"range": "fixture"}]], stream)
            receipt = {"schema": 1, "pin": PIN, "source": "NVD", "acquired": 1000,
                       "files": {data.name: digest(data)}}
            path = stage / "receipt.json"
            path.write_text(json.dumps(receipt))
            read_stage("NVD", stage, now=1010)
            with self.assertRaises(ValueError):
                read_stage("OSV", stage, now=1010)
            with self.assertRaises(ValueError):
                read_stage("NVD", stage, now=1000 + 43201)
            with data.open("ab") as stream:
                stream.write(b"altered")
            with self.assertRaises(ValueError):
                read_stage("NVD", stage, now=1010)

    def test_all_upstream_sources_retained(self):
        self.assertEqual(set(SOURCES), {"NVD", "OSV", "GAD", "REDHAT", "CURL",
                                        "PURL2CPE", "EPSS"})

    def test_database_receipt_is_required_and_fresh(self):
        import sqlite3
        from verify_advisory_db import verify, REQUIRED_SOURCES
        with tempfile.TemporaryDirectory() as work:
            path = Path(work) / "cve.db"
            with sqlite3.connect(path) as db:
                db.execute("CREATE TABLE cve_severity(data_source TEXT)")
                db.executemany("INSERT INTO cve_severity VALUES (?)",
                               [(source,) for source in REQUIRED_SOURCES])
                db.execute("CREATE TABLE cve_range(id INTEGER)")
                db.execute("INSERT INTO cve_range VALUES (1)")
            now = path.stat().st_mtime
            with self.assertRaises(FileNotFoundError):
                verify(path, now=now, require_receipt=True)
            receipt = path.with_name("db-receipt.json")
            receipt.write_text(json.dumps({"pin": PIN, "acquired": now, "sha256": digest(path)}))
            verify(path, now=now, require_receipt=True)
            receipt.write_text(json.dumps({"pin": PIN, "acquired": now - 86401, "sha256": digest(path)}))
            with self.assertRaises(ValueError):
                verify(path, now=now, require_receipt=True)
