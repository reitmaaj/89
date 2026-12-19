#!/usr/bin/env python3
"""Preserve a CI command's combined transcript and exit status as artifacts.

This is diagnostic infrastructure, not an analyzer: a failed command still
fails its calling job. Use distinct report stems for separate commands.
"""
import json
from pathlib import Path
import subprocess
import sys


def capture(stem, command):
    stem = Path(stem)
    stem.parent.mkdir(parents=True, exist_ok=True)
    transcript = stem.with_suffix(".log")
    status = 1
    with transcript.open("wb") as log:
        try:
            with subprocess.Popen(command, stdout=subprocess.PIPE,
                                  stderr=subprocess.STDOUT) as proc:
                for line in iter(proc.stdout.readline, b""):
                    log.write(line)
                    sys.stdout.buffer.write(line)
                    sys.stdout.buffer.flush()
                status = proc.wait()
        except OSError as exc:
            message = (str(exc) + "\n").encode()
            log.write(message)
            sys.stderr.buffer.write(message)
    stem.with_suffix(".json").write_text(json.dumps({
        "command": command, "returncode": status,
        "transcript": transcript.name,
    }, indent=2) + "\n")
    return status if status >= 0 else 128 - status


if __name__ == "__main__":
    if len(sys.argv) < 3:
        raise SystemExit("usage: capture.py REPORT_STEM COMMAND [ARG ...]")
    sys.exit(capture(sys.argv[1], sys.argv[2:]))
