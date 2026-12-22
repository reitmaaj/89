"""Validate exact, short-lived portable equivalence evidence.

Signature verification and the fresh image scan belong to the trusted-reuse
workflow job. This module never accepts a mutable tag or candidate observation.
"""
import argparse
from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path
import re
import sys
import subprocess
from config import CI_DEPS

from equivalence_manifest import expected_configurations
from fingerprint import fingerprint, read_tree

SHA = re.compile(r"[0-9a-f]{40}")
DIGEST = re.compile(r"[0-9a-f]{64}")
FIELDS = {"image", "publisher_sha", "equivalence_sha", "manifest_sha256",
          "run_id", "expires_at"}
MAX_AGE = 7 * 24 * 3600


def policy(raw, repo, now=None):
    val = json.loads(raw)
    if not isinstance(val, dict) or set(val) != FIELDS:
        raise ValueError("invalid policy fields")
    if not re.fullmatch(r"ghcr\.io/" + re.escape(repo.lower()) +
                        r"-ci@sha256:[0-9a-f]{64}", val["image"]):
        raise ValueError("invalid immutable image")
    if not all(SHA.fullmatch(val[k]) for k in ("publisher_sha", "equivalence_sha")):
        raise ValueError("invalid pinned signer revisions")
    if not DIGEST.fullmatch(val["manifest_sha256"]):
        raise ValueError("invalid pinned manifest digest")
    if type(val["run_id"]) is not int or val["run_id"] <= 0:
        raise ValueError("invalid run ID")
    now = datetime.now(timezone.utc).timestamp() if now is None else now
    if type(val["expires_at"]) is not int or not now < val["expires_at"] <= now + MAX_AGE:
        raise ValueError("missing, expired or excessively long policy")
    return val


def verify_run(run, approved, now=None):
    now = datetime.now(timezone.utc).timestamp() if now is None else now
    created = datetime.fromisoformat(run["createdAt"].replace("Z", "+00:00")).timestamp()
    if (run["conclusion"] != "success" or run["headBranch"] != "main"
            or run["event"] != "workflow_dispatch"
            or run["headSha"] != approved["equivalence_sha"]
            or not 0 <= now - created <= MAX_AGE):
        raise ValueError("equivalence run is not an eligible recent main success")


def matching(manifest_bytes, approved, entries):
    if hashlib.sha256(manifest_bytes).hexdigest() != approved["manifest_sha256"]:
        raise ValueError("manifest digest mismatch")
    manifest = json.loads(manifest_bytes)
    if (manifest.get("schema") != "ci-equivalence-v1"
            or manifest.get("image") != approved["image"]
            or manifest.get("checkout") != approved["equivalence_sha"]):
        raise ValueError("manifest provenance mismatch")
    expected = {(lib, "/".join((compiler, standard, mode)))
                for lib, compiler, standard, mode in expected_configurations()}
    observed = set()
    result = {}
    for row in manifest["observations"]:
        key = (row["library"], row["profile"])
        if key not in expected or key in observed or row["outcome"] != "success":
            raise ValueError("unknown, duplicate or unsuccessful profile")
        if not DIGEST.fullmatch(row["source"]):
            raise ValueError("invalid source fingerprint")
        digests = row["comparison_digests"]
        if set(digests) != {"host-commands.json", "container-commands.json",
                            "inventory.txt", "host-root.txt"} or not all(
                                DIGEST.fullmatch(v) for v in digests.values()):
            raise ValueError("invalid comparison evidence")
        observed.add(key)
        if fingerprint(entries, *key) == row["source"]:
            result["/".join(key)] = {
                "source": row["source"], "image": approved["image"],
                "checkout": approved["equivalence_sha"],
                "manifest_sha256": approved["manifest_sha256"],
            }
    if observed != expected:
        raise ValueError("incomplete equivalence matrix")
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("command", choices=("policy", "match", "receipt", "eligible"))
    parser.add_argument("args", nargs="*")
    ns = parser.parse_args()
    if ns.command == "eligible":
        base, = ns.args
        paths = subprocess.check_output(["git", "diff", "--name-only", "--no-renames", "-z", base, "HEAD", "--"]) if base else b""
        names = [x.decode("utf-8", "surrogateescape").split("/", 1)[0] for x in paths.split(b"\0") if x]
        print("eligible=" + str(bool(names) and all(x in CI_DEPS for x in names)).lower())
        return 0
    if ns.command == "receipt":
        library, profile, destination = ns.args
        receipts = json.loads(os.environ.get("TRUSTED_PORTABLE_PROFILES", "{}"))
        receipt = receipts.get(library + "/" + profile)
        if not receipt or receipt["source"] != fingerprint(read_tree(), library, profile):
            return 1
        Path(destination).write_text(json.dumps(receipt, sort_keys=True) + "\n")
        return 0
    approved = policy(os.environ["CI_PORTABLE_REUSE_POLICY"], os.environ["GITHUB_REPOSITORY"])
    if ns.command == "policy":
        for key, value in approved.items():
            print(f"{key}={value}")
    else:
        run, manifest = map(Path, ns.args)
        verify_run(json.loads(run.read_text()), approved)
        print(json.dumps(matching(manifest.read_bytes(), approved, read_tree(root=Path(os.environ['GITHUB_WORKSPACE']))),
                         separators=(",", ":"), sort_keys=True))
    return 0


if __name__ == "__main__":
    sys.exit(main())
