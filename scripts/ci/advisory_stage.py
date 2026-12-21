"""Acquire independent scanner feed checkpoints and assemble the native DB.

Only validated completed stages are saved; no pickle or executable artifact.
The pinned upstream scanner handles parsing, normalization and database writes.
"""
import argparse
import asyncio
import datetime as dt
import gzip
import hashlib
import json
import logging
import os
from pathlib import Path
import re
import shutil
import time

PIN = "205a3a9fa1b458a340289a563d260c65b223d85e"
SOURCES = ("NVD", "OSV", "GAD", "REDHAT", "CURL", "PURL2CPE", "EPSS")
MANDATORY = {"NVD", "OSV", "GAD", "REDHAT"}
MAX_STAGE_AGE = 12 * 3600


def digest(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def validate_metadata(metadata, now=None):
    """Reject missing annual files, absent hashes and an outdated current year."""
    now = dt.datetime.now(dt.timezone.utc) if now is None else now
    entries = {}
    for url, meta in metadata.items():
        match = re.search(r"/nvdcve-2\.0-(\d{4})\.json\.$", url)
        if match:
            year = int(match[1])
            if not meta or not re.fullmatch(r"[a-fA-F0-9]{64}", meta.get("sha256", "").strip()):
                raise ValueError(f"NVD {year}: missing checksum")
            entries[year] = meta
    expected = set(range(2002, now.year + 1))
    if set(entries) != expected:
        raise ValueError(f"NVD annual metadata incomplete: {sorted(expected - entries.keys())}")
    stamp = dt.datetime.fromisoformat(entries[now.year]["lastModifiedDate"].strip().replace("Z", "+00:00"))
    if stamp.tzinfo is None:
        raise ValueError("NVD metadata missing timezone")
    if not 0 <= (now - stamp).total_seconds() <= 86400:
        raise ValueError("NVD current-year feed is stale or future-dated")
    return expected


def validate_payload(source, payload):
    if source not in SOURCES:
        raise ValueError("unknown source")
    if source in MANDATORY:
        if not isinstance(payload, (tuple, list)) or len(payload) != 2 or not all(
                isinstance(rows, (tuple, list)) and rows for rows in payload):
            raise ValueError(f"{source}: empty mandatory CVE or affected range data")
    elif source == "CURL":
        if not isinstance(payload, (list, tuple)) or len(payload) != 2 or not payload[1]:
            raise ValueError("CURL: no affected ranges")


class FeedErrors(logging.Handler):
    def __init__(self):
        super().__init__(logging.WARNING)
        self.errors = []

    def emit(self, record):
        msg = record.getMessage()
        # Mandatory sources must not silently skip failed inputs, even if
        # upstream returns successful partial data. Recovered retries are fine.
        if record.levelno >= logging.ERROR or re.search(
                r"skipping|download failed|corrupted ZIP|invalid data", msg, re.I):
            self.errors.append(msg)


def make_source(name):
    from cve_bin_tool.data_sources import (nvd_source, osv_source, gad_source,
        redhat_source, curl_source, purl2cpe_source, epss_source)
    constructors = {
        "NVD": lambda: nvd_source.NVD_Source(
            nvd_type="json-mirror", feed="https://mirror.cveb.in/nvd/json/cve/2.0"),
        "OSV": osv_source.OSV_Source, "GAD": gad_source.GAD_Source,
        "REDHAT": redhat_source.REDHAT_Source, "CURL": curl_source.Curl_Source,
        "PURL2CPE": purl2cpe_source.PURL2CPE_Source, "EPSS": epss_source.Epss_Source,
    }
    source = constructors[name]()
    if hasattr(source, "incremental_update"):
        source.incremental_update = False
    return source


async def acquire(name, stage):
    from cve_bin_tool.database_defaults import DISK_LOCATION_DEFAULT
    from cve_bin_tool.log import LOGGER
    started = time.time()
    DISK_LOCATION_DEFAULT.mkdir(parents=True, exist_ok=True)
    source = make_source(name)
    expected_years = None
    if name == "NVD":
        original = source.nist_scrape

        async def checked(session):
            nonlocal expected_years
            metadata = await original(session)
            expected_years = validate_metadata(metadata)
            return metadata
        source.nist_scrape = checked

    handler = FeedErrors()
    LOGGER.addHandler(handler)
    try:
        payload, actual_name = await source.get_cve_data()
    finally:
        LOGGER.removeHandler(handler)
    if actual_name != ("Curl" if name == "CURL" else name):
        raise ValueError(f"source mismatch: {actual_name} != {name}")
    if name in MANDATORY and handler.errors:
        raise ValueError(f"{name}: scanner reported incomplete acquisition")
    if name == "NVD" and (expected_years is None or set(source.nvd_years()) != expected_years):
        raise ValueError("Incomplete NVD annual checkpoint")
    validate_payload(name, payload)
    stage.mkdir(parents=True, exist_ok=True)
    data = stage / "payload.json.gz"
    with gzip.open(data, "wt", encoding="utf-8", compresslevel=3) as stream:
        json.dump(payload, stream, separators=(",", ":"), allow_nan=False)
    files = {data.name: digest(data)}
    if name == "PURL2CPE":
        db = DISK_LOCATION_DEFAULT / "purl2cpe" / "purl2cpe.db"
        if db.is_file():
            shutil.copyfile(db, stage / db.name)
            files[db.name] = digest(stage / db.name)
        else:
            print("::warning::Upstream optional PURL2CPE feed unavailable")
    if name == "EPSS" and payload is None:
        print("::warning::Upstream optional EPSS score feed unavailable")
    receipt = {"schema": 1, "pin": PIN, "source": name, "acquired": started, "files": files}
    (stage / "receipt.json").write_text(json.dumps(receipt), encoding="utf-8")
    print(f"{name}: completed stage")


def read_stage(name, stage, now=None, load=True):
    now = time.time() if now is None else now
    receipt = json.loads((stage / "receipt.json").read_text())
    if receipt["schema"] != 1 or receipt["pin"] != PIN or receipt["source"] != name:
        raise ValueError("stage provenance mismatch")
    if not 0 <= now - receipt["acquired"] <= MAX_STAGE_AGE:
        raise ValueError("stale or future-dated stage")
    files = receipt["files"]
    allowed = {"payload.json.gz"}
    if name == "PURL2CPE":
        allowed.add("purl2cpe.db")
    if "payload.json.gz" not in files or not set(files) <= allowed:
        raise ValueError("unexpected stage inventory")
    for filename, sha in files.items():
        if digest(stage / filename) != sha:
            raise ValueError("stage digest mismatch")
    if not load:
        return receipt, None
    with gzip.open(stage / "payload.json.gz", "rt", encoding="utf-8") as stream:
        payload = json.load(stream)
    validate_payload(name, payload)
    return receipt, payload


def assemble(root):
    from cve_bin_tool.cvedb import CVEDB
    from cve_bin_tool.database_defaults import DISK_LOCATION_DEFAULT
    from verify_advisory_db import verify
    if DISK_LOCATION_DEFAULT.exists():
        raise ValueError("assembly requires a clean scanner cache")
    DISK_LOCATION_DEFAULT.mkdir(parents=True)
    db = CVEDB(sources=[], version_check=False)
    oldest = time.time()
    for name in SOURCES:
        stage = root / ("advisory-stage-" + name)
        receipt, payload = read_stage(name, stage)
        oldest = min(oldest, receipt["acquired"])
        db.data.append((payload, "Curl" if name == "CURL" else name))
        if name == "PURL2CPE" and "purl2cpe.db" in receipt["files"]:
            dest = DISK_LOCATION_DEFAULT / "purl2cpe"
            dest.mkdir()
            shutil.copyfile(stage / "purl2cpe.db", dest / "purl2cpe.db")
    # Same sequence as the pinned upstream refresh_cache_and_update_db,
    # except network acquisition happened in independently verified jobs.
    db.init_database()
    db.populate_db()
    db.ensure_range_indexes()
    db.create_exploit_db()
    db.update_exploits()
    db.db_close()
    path = DISK_LOCATION_DEFAULT / "cve.db"
    os.utime(path, (oldest, oldest))
    verify(path, max_age=MAX_STAGE_AGE)
    (path.parent / "db-receipt.json").write_text(json.dumps({
        "pin": PIN, "acquired": oldest, "sha256": digest(path)}), encoding="utf-8")
    verify(path, max_age=MAX_STAGE_AGE, require_receipt=True)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("command", choices=("acquire", "check", "assemble"))
    parser.add_argument("path", type=Path)
    parser.add_argument("--source", choices=SOURCES)
    args = parser.parse_args()
    if args.command == "assemble":
        assemble(args.path)
    elif not args.source:
        parser.error("--source required")
    elif args.command == "acquire":
        asyncio.run(acquire(args.source, args.path))
    else:
        read_stage(args.source, args.path)
        print(f"{args.source}: complete fresh checkpoint")


if __name__ == "__main__":
    main()
