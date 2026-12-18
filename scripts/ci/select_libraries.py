"""Select affected libraries, conservatively rebuilding dependents."""
import argparse
import json
import subprocess
from pathlib import PurePosixPath
from config import CI_DEPS as DEPS, ROOT

def select(paths):
    if not paths:
        return sorted(DEPS)
    affected = set()
    for path in paths:
        name = PurePosixPath(path).parts[0]
        if name not in DEPS:
            return sorted(DEPS)
        affected.add(name)
    while True:
        new = affected | {name for name, deps in DEPS.items() if affected.intersection(deps)}
        if new == affected:
            return sorted(affected)
        affected = new

def validate_inventory(names):
    found = {name for name in names if name.startswith("lib") and name.endswith("89")}
    if found != set(DEPS):
        raise ValueError(f"library inventory mismatch: unconfigured={sorted(found - set(DEPS))}; missing={sorted(set(DEPS) - found)}")

def main():
    validate_inventory(p.name for p in ROOT.iterdir() if p.is_dir())
    parser = argparse.ArgumentParser()
    parser.add_argument("--base")
    parser.add_argument("--library", default="all")
    args = parser.parse_args()
    if args.base and args.library != "all":
        parser.error("base and a selected library are mutually exclusive")
    if args.library != "all":
        if args.library not in DEPS:
            parser.error("unknown library")
        selected = select([args.library])
    elif args.base:
        raw = subprocess.check_output(
            ["git", "diff", "--name-only", "--no-renames", "-z", args.base, "HEAD", "--"],
            cwd=ROOT,
        )
        selected = select([p.decode("utf-8", "surrogateescape") for p in raw.split(b"\0") if p])
    else:
        selected = sorted(DEPS)
    print("libraries=" + json.dumps(selected, separators=(",", ":")))
    print("cat=" + str("libcat89" in selected).lower())

if __name__ == "__main__":
    main()
