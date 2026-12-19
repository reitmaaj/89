#!/usr/bin/env python3
"""Enforce the CI matrix even in recipes hardcoding cc/gcc/clang or -std=c89."""
import json
import os
from pathlib import Path
import subprocess
import shutil
import sys

cxx = Path(sys.argv[0]).name.endswith("++")
compiler = os.environ["CI_REAL_CXX" if cxx else "CI_REAL_CC"]
args = sys.argv[1:]
if not cxx:
    args = [a for a in args if not a.startswith("-std=")]
    args += ["-std=" + os.environ["CI_STANDARD"], "-pedantic-errors",
             "-Wall", "-Wextra", "-Werror", "-Wstrict-prototypes",
             "-Wmissing-prototypes", "-Wold-style-definition", "-Wshadow",
             "-Wundef", "-Wformat=2", "-Wconversion", "-Wsign-conversion"]
    if os.environ["CI_STANDARD"] == "c89":
        args += ["-Wno-long-long"]

mode = os.environ.get("CI_MODE", "test")
if mode in ("sanitize", "lto", "fanalyzer", "debug", "release", "coverage", "valgrind"):
    args = [a for a in args if a not in ("-O0", "-O1", "-O2", "-O3", "-Os", "-Og")]
    if mode in ("debug", "valgrind", "coverage"):
        args += ["-O0", "-g"]
        if mode == "coverage":
            args += ["--coverage"]
    elif mode == "release":
        args += ["-O2", "-g"]
    elif mode == "sanitize":
        args += ["-O1", "-g", "-fno-omit-frame-pointer",
                 "-fsanitize=address,undefined", "-fno-sanitize-recover=all"]
    elif mode == "lto":
        args += ["-O2", "-flto", "-Werror=lto-type-mismatch"]
    elif not cxx:
        args += ["-O0", "-fanalyzer", "-Werror"]
if os.environ.get("CI_ARCH") == "32":
    args += ["-m32"]
# Reconstruct a compile-only entry for each actual source, including sources
# compiled in a compile-and-link invocation. Retain defines and include paths.
log = os.environ.get("CI_COMMAND_LOG")
sources = [a for a in args if not a.startswith("-") and
           Path(a).suffix in (".c", ".cc", ".cpp", ".cxx", ".C") and Path(a).is_file()
           and "ci-headers" not in Path(a).resolve().parts]
if log and sources:
    flags = []
    it = iter(args)
    for a in it:
        if a == "-o":
            next(it, None)
        elif a in sources or a in ("-c", "-fsyntax-only") or a.startswith(
                ("-l", "-L", "-Wl,")) or Path(a).suffix in (".a", ".o", ".so"):
            continue
        else:
            flags.append(a)
    with open(log, "a", encoding="utf-8") as f:
        for source in sources:
            f.write(json.dumps({"directory": os.getcwd(),
                                "file": str(Path(source).resolve()),
                                "arguments": [compiler, *flags, "-c", source]}) + "\n")
# Cache only ordinary compile-only invocations. Keep analyzer, LTO, coverage,
# CodeQL tracing, linking and syntax-only invocations outside the cache.
# The compilation database above records the real compiler, never ccache.
command = [compiler, *args]
if (os.environ.get("CI_USE_CCACHE") == "1"
        and mode in ("debug", "release", "sanitize")
        and "-c" in args and "-fsyntax-only" not in args
        and len(sources) == 1
        and not any(a.startswith(("-fanalyzer", "-flto", "--coverage",
                                  "-fprofile", "-Xclang")) for a in args)):
    cache = shutil.which("ccache")
    if cache:
        command.insert(0, cache)
sys.exit(subprocess.call(command))
