#!/usr/bin/env python3
"""Check advisory database integrity, source coverage and freshness."""
from pathlib import Path
import sqlite3
import argparse
import time
import json
import hashlib

REQUIRED_SOURCES = {"NVD", "OSV", "GAD", "REDHAT"}
MAX_AGE = 24 * 60 * 60
PIN = "205a3a9fa1b458a340289a563d260c65b223d85e"


def verify(path, now=None, max_age=MAX_AGE, require_receipt=False):
    if not 0 < max_age <= MAX_AGE:
        raise ValueError("invalid advisory freshness bound")
    path = Path(path).resolve()
    age = (time.time() if now is None else now) - path.stat().st_mtime
    if age < 0 or age > max_age:
        raise ValueError(f"advisory database age outside 0..{max_age}s: {age:.0f}s")
    if require_receipt:
        receipt = json.loads(path.with_name("db-receipt.json").read_text())
        acquired = receipt["acquired"]
        if receipt["pin"] != PIN or not 0 <= (time.time() if now is None else now) - acquired <= max_age:
            raise ValueError("unapproved scanner revision or stale stage receipt")
        with path.open("rb") as stream:
            if hashlib.file_digest(stream, "sha256").hexdigest() != receipt["sha256"]:
                raise ValueError("verified database digest mismatch")
    with sqlite3.connect(path.as_uri() + "?mode=ro", uri=True) as db:
        if db.execute("PRAGMA quick_check").fetchall() != [("ok",)]:
            raise ValueError("advisory database integrity check failed")
        sources = dict(db.execute(
            "SELECT data_source, COUNT(*) FROM cve_severity GROUP BY data_source"
        ))
        missing = REQUIRED_SOURCES - sources.keys()
        if missing:
            raise ValueError("missing advisory feeds: " + ", ".join(sorted(missing)))
        if not db.execute("SELECT EXISTS(SELECT 1 FROM cve_range)").fetchone()[0]:
            raise ValueError("missing affected-version ranges")
    print(f"Advisory database age: {age:.0f}s; entries by source: {sources}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("database")
    parser.add_argument("--max-age", type=int, default=MAX_AGE)
    parser.add_argument("--require-receipt", action="store_true")
    args = parser.parse_args()
    verify(args.database, max_age=args.max_age, require_receipt=args.require_receipt)
