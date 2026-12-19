"""Compare actual compilation command inventories across clean build roots."""
import argparse
import json
from pathlib import Path


def inventory(path, root):
    root = root.rstrip("/")
    def normalize(value):
        return value.replace(root, "<source>")
    rows = json.loads(Path(path).read_text())
    if not isinstance(rows, list) or not rows:
        raise ValueError("empty or invalid compilation database")
    result = set()
    for row in rows:
        args = row["arguments"]
        if not isinstance(args, list) or not args or not all(isinstance(a, str) for a in args):
            raise ValueError("invalid compiler arguments")
        normalized = [Path(args[0]).name, *[normalize(a) for a in args[1:]]]
        result.add((normalize(row["directory"]), normalize(row["file"]), tuple(normalized)))
    return result


def compare(host, host_root, container, container_root):
    left = inventory(host, host_root)
    right = inventory(container, container_root)
    print(f"Host commands: {len(left)}; container commands: {len(right)}")
    if left != right:
        for label, rows in (("Host only", left - right), ("Container only", right - left)):
            print(label + ":")
            for row in sorted(rows):
                print(json.dumps(row))
        return 1
    print("Equivalent normalized compile-command inventories")
    return 0


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("host")
    parser.add_argument("host_root")
    parser.add_argument("container")
    parser.add_argument("container_root")
    args = parser.parse_args()
    raise SystemExit(compare(args.host, args.host_root, args.container, args.container_root))
