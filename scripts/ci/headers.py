#!/usr/bin/env python3
"""Compile each public header and combined/repeated includes; link real clients."""
import os
from pathlib import Path
import subprocess
import sys
from config import ROOT, DEPS, SMOKE, includes, archives

lib = sys.argv[1]
d = ROOT / lib
work = d / "build" / "ci-headers"
work.mkdir(parents=True, exist_ok=True)
headers = sorted(str(p.relative_to(d / "include")).replace(os.sep, "/")
                 for p in (d / "include").rglob("*.h"))
assert headers
incs = ["-I" + str(p) for p in includes(lib)]
libs = archives(lib)
if lib == "libcat89":
    core = d / "build" / "core" / "libcat89.a"
    if core.exists():
        libs = [core]
if lib == "libpmr89":
    # The core smoke does not depend on the optional text archive.
    libs = libs[:1]
if lib == "libdldb89":
    extra = ["-lsqlite3"]
else:
    extra = []
extra += ["-lm"]
runner = ["valgrind", "--leak-check=full", "--show-leak-kinds=all",
          "--errors-for-leak-kinds=definite,indirect,possible", "--error-exitcode=1"] if os.environ.get("CI_MODE") == "valgrind" else []
for suffix, compiler, modes in [
    (".c", os.environ["CC"], [os.environ["CI_STANDARD"]]),
    (".cpp", os.environ["CXX"], ["c++98", "c++23"]),
]:
    for standard in modes:
        flags = ["-std=" + standard, "-pedantic-errors", "-Wall", "-Wextra", "-Werror"]
        if standard in ("c89", "c++98"):
            flags += ["-Wno-long-long"]
        for i, hs in enumerate([[h] for h in headers] + [headers + headers[::-1], headers[::-1] + headers]):
            src = work / (f"{standard}-{i}" + suffix)
            src.write_text("".join(f"#include <{h}>\n" for h in hs) +
                           "int main(void) { return 0; }\n")
            subprocess.run([compiler, *flags, *incs, "-fsyntax-only", str(src)], check=True)
        src = work / ("smoke-" + standard + suffix)
        src.write_text(f"#include <{lib[3:]}.h>\nint main(void) {{ {SMOKE[lib]} }}\n")
        exe = work / ("smoke-" + standard)
        subprocess.run([compiler, *flags, *incs, str(src), *map(str, libs), *extra,
                        "-o", str(exe)], check=True)
        subprocess.run([*runner, str(exe)], check=True)
        if suffix == ".cpp":
            for client in sorted((d / "test" / "cpp").glob("*.cpp")):
                exe = work / (client.stem + "-" + standard)
                subprocess.run([compiler, *flags, *incs, str(client),
                                *map(str, archives(lib)), *extra,
                                "-o", str(exe)], check=True)
                subprocess.run([*runner, str(exe)], check=True)
