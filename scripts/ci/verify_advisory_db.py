#!/usr/bin/env python3
"""Check the pinned CVE Binary Tool 3.4 cache before saving or scanning."""
from pathlib import Path
import sqlite3
import sys
import time

REQUIRED_SOURCES = {"NVD", "OSV", "GAD", "REDHAT"}
MAX_AGE = 24 * 60 * 60


def verify(path, now=None):
    path = Path(path).resolve()
    age = (time.time() if now is None else now) - path.stat().st_mtime
    if age < 0 or age > MAX_AGE:
        raise ValueError(f"advisory database age outside 0..24h: {age:.0f}s")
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
    verify(sys.argv[1])
