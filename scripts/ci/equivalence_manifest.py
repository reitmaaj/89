"""Aggregate complete, successful host/image comparison artifacts.

This does not authorize skipped CI. The caller must enforce trusted workflow
provenance and an immutable execution environment before using the report.
"""
import argparse
import hashlib
import itertools
import json
from pathlib import Path
import re
import subprocess

from compare_compile_inventory import inventory
from config import CI_DEPS
from fingerprint import fingerprint, read_tree

PROFILES = tuple(itertools.product(("gcc", "clang"), ("c89", "c23"),
                                  ("debug", "release", "sanitize")))


def expected_configurations():
    return {(library, compiler, standard, mode)
            for library in CI_DEPS for compiler, standard, mode in PROFILES}


def read_reports(directory):
    expected = {"-".join(config): config for config in expected_configurations()}
    observed = {}
    for status in Path(directory).rglob("status.txt"):
        label = status.parent.name
        if label not in expected or label in observed:
            raise ValueError(f"unknown or duplicate equivalence result: {label}")
        if status.read_text().strip() != "host=0 container=0":
            raise ValueError(f"failed comparison: {label}")
        if "Equivalent normalized compile-command inventories" not in (
                status.parent / "inventory.txt").read_text():
            raise ValueError(f"missing compilation inventory agreement: {label}")
        host_root = (status.parent / "host-root.txt").read_text().strip()
        if not host_root.startswith("/"):
            raise ValueError(f"invalid host build root: {label}")
        if inventory(status.parent / "host-commands.json", host_root) != inventory(
                status.parent / "container-commands.json", "/work"):
            raise ValueError(f"compilation inventory mismatch: {label}")
        files = ("host-commands.json", "container-commands.json", "inventory.txt", "host-root.txt")
        observed[label] = {name: hashlib.sha256(
            (status.parent / name).read_bytes()).hexdigest() for name in files}
    if set(observed) != set(expected):
        raise ValueError("incomplete portable equivalence matrix")
    return expected, observed


def create_manifest(directory, image):
    if not re.fullmatch(r"ghcr\.io/[a-z0-9._/-]+@sha256:[0-9a-f]{64}", image):
        raise ValueError("expected an immutable GHCR image reference")
    expected, observed = read_reports(directory)
    source = read_tree()
    return {"schema": "ci-equivalence-v1", "image": image,
            "checkout": subprocess.check_output(["git", "rev-parse", "HEAD"], text=True).strip(),
            "observations": [
                {"library": config[0], "profile": "/".join(config[1:]),
                 "source": fingerprint(source, config[0], "/".join(config[1:])),
                 "outcome": "success", "comparison_digests": observed[label]}
                for label, config in sorted(expected.items())
            ]}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("image")
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.write_text(json.dumps(create_manifest(args.directory, args.image),
                                      indent=2, sort_keys=True) + "\n")
