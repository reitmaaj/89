"""Conservative source fingerprints for CI reporting and compiler-cache keys.

These identify tracked inputs, not verified successful results. The actual
runner image, tool binaries, dependency resolution and advisory data are not
fully pinned, so these fingerprints must never authorize skipped checks.
"""
import argparse
import hashlib
import json
import subprocess
from pathlib import PurePosixPath

from config import CI_DEPS, ROOT

SCHEMA = "ci-source-v1"


def read_tree(revision="HEAD", root=ROOT):
    raw = subprocess.check_output(
        ["git", "ls-tree", "-r", "-z", "--full-tree", revision], cwd=root)
    entries = {}
    for entry in raw.split(b"\0"):
        if not entry:
            continue
        metadata, path = entry.split(b"\t", 1)
        mode, kind, oid = metadata.decode("ascii").split()
        entries[path.decode("utf-8", "surrogateescape")] = (mode, kind, oid)
    return entries


def closure(library, graph=CI_DEPS):
    visited = set()
    pending = [library]
    while pending:
        name = pending.pop()
        if name not in visited:
            if name not in graph:
                raise ValueError("unregistered library: " + name)
            visited.add(name)
            pending.extend(graph[name])
    return visited


def fingerprint(entries, library, profile="", graph=CI_DEPS):
    relevant = closure(library, graph)
    # Include every non-library tracked path until a narrower shared-input
    # manifest can be independently verified. Unknown paths invalidate all.
    inputs = []
    for path, metadata in sorted(entries.items()):
        top = PurePosixPath(path).parts[0]
        if top in relevant or top not in graph:
            inputs.append((path, *metadata))
    payload = json.dumps([SCHEMA, library, profile, inputs],
                         ensure_ascii=True, separators=(",", ":"))
    return hashlib.sha256(payload.encode("ascii")).hexdigest()


def report(current, previous=None):
    rows = []
    for library in sorted(CI_DEPS):
        key = fingerprint(current, library)
        old = fingerprint(previous, library) if previous is not None else None
        rows.append((library, key, old == key if old is not None else None))
    print("### CI tracked-input fingerprints (not validation results)")
    print("| Library | SHA-256 | Same as comparison tree |")
    print("| --- | --- | --- |")
    for library, key, unchanged in rows:
        status = "unknown" if unchanged is None else "yes" if unchanged else "no"
        print(f"| {library} | `{key}` | {status} |")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--library", choices=sorted(CI_DEPS))
    parser.add_argument("--profile", default="")
    parser.add_argument("--compare")
    options = parser.parse_args()
    current = read_tree()
    if options.library:
        print(fingerprint(current, options.library, options.profile))
    else:
        previous = read_tree(options.compare) if options.compare else None
        report(current, previous)


if __name__ == "__main__":
    main()
