"""Observed CI inputs and outcomes; never an authorization to skip a check.

Hosted runner images, mutable action tags and external dependencies are not
yet hermetic. Receipts are useful for comparing observed configurations but
are not signed attestations or authoritative validation results.
"""
import argparse
import hashlib
import json
import os
import platform
from pathlib import Path
import shutil
import subprocess

from fingerprint import fingerprint, read_tree

SCHEMA = "ci-observation-v1"
TOOLS = ("gcc-14", "g++-14", "clang-19", "clang++-19", "ld", "ar",
         "make", "just", "python3")


def digest(value):
    return hashlib.sha256(json.dumps(value, sort_keys=True,
                                     separators=(",", ":")).encode()).hexdigest()


def file_digest(path):
    with open(path, "rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def output(command):
    return subprocess.check_output(command, text=True, stderr=subprocess.STDOUT).strip()


def observe_environment():
    tools = {}
    for name in TOOLS:
        path = shutil.which(name)
        if path:
            real = Path(path).resolve()
            tools[name] = {"sha256": file_digest(real),
                           "version": output([str(real), "--version"])}
    packages = sorted(output(["dpkg-query", "-W", "-f",
                              "${Package}:${Architecture}=${Version}\\n"]).splitlines())
    return {"os": platform.system(), "machine": platform.machine(),
            "kernel": platform.release(),
            "runner_image": os.environ.get("ImageOS", ""),
            "runner_version": os.environ.get("ImageVersion", ""),
            "packages_sha256": digest(packages), "tools": tools}


def observation(library, profile, environment):
    return {"schema": SCHEMA, "library": library, "profile": profile,
            "source": fingerprint(read_tree(), library, profile),
            "environment": digest(environment), "environment_detail": environment,
            "checkout": output(["git", "rev-parse", "HEAD"]),
            "workflow_ref": os.environ.get("GITHUB_WORKFLOW_REF", ""),
            "run_id": os.environ.get("GITHUB_RUN_ID", ""),
            "run_attempt": os.environ.get("GITHUB_RUN_ATTEMPT", ""),
            "outcome": "not-executed"}


def candidate_match(current, previous):
    """Report a matching successful observation, not trusted proof."""
    if current.get("schema") != SCHEMA or previous.get("schema") != SCHEMA:
        return False
    if previous.get("outcome") != "success":
        return False
    fields = ("library", "profile", "source", "environment")
    return all(current.get(k) and current[k] == previous.get(k) for k in fields)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)
    capture = sub.add_parser("capture")
    capture.add_argument("library")
    capture.add_argument("profile")
    capture.add_argument("destination", type=Path)
    finish = sub.add_parser("finish")
    finish.add_argument("destination", type=Path)
    finish.add_argument("outcome", choices=("success", "failure", "cancelled", "skipped"))
    compare = sub.add_parser("compare")
    compare.add_argument("current", type=Path)
    compare.add_argument("previous", type=Path)
    args = parser.parse_args()
    if args.command == "capture":
        result = observation(args.library, args.profile, observe_environment())
        args.destination.parent.mkdir(parents=True, exist_ok=True)
    elif args.command == "finish":
        result = json.loads(args.destination.read_text())
        result["outcome"] = args.outcome
    else:
        matches = candidate_match(json.loads(args.current.read_text()),
                                  json.loads(args.previous.read_text()))
        print("Matching observation (not trusted proof):", matches)
        return
    args.destination.write_text(json.dumps(result, indent=2, sort_keys=True) + "\n")


if __name__ == "__main__":
    main()
