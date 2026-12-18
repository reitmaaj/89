#!/usr/bin/env python3
"""Audit the real static archives and require whole-archive link resolution."""
import os
from pathlib import Path
import re
import subprocess
import sys
from config import ROOT, DEPS, includes, archives

lib = sys.argv[1]
d = ROOT / lib
prefix = lib[3:] + "_"
inventory = set((ROOT / "scripts/ci/symbols" / (lib + ".txt")).read_text().split())
paths = archives(lib)
if lib == "libmcmc89":
    paths = [d / "build/libmcmc89-diagnostics.a", d / "build/libmcmc89-stdlib.a", *paths]
if lib == "libpmr89":
    paths = [d / "build/libpmr89_text.a", *paths]
own = [p for p in paths if p.is_relative_to(d / "build")]
private_headers = list((d / "src").rglob("*.h"))
# Extension implementations own private declarations just like core src/.
private_headers.extend((d / "extensions").glob("*/src/**/*.h"))
private_text = "\n".join(p.read_text(errors="replace") for p in private_headers)
errors = []
for artifact in own:
    print("SYMBOLS", artifact)
    output = subprocess.check_output(["nm", "-g", "--defined-only", str(artifact)], text=True)
    print(output)
    for line in output.splitlines():
        fields = line.split()
        if len(fields) != 3:
            continue
        name = fields[-1]
        if not name.startswith(prefix):
            errors.append(f"{artifact.name}: unexpected namespace: {name}")
        elif name not in inventory and not (
            name.startswith(prefix + "priv_") and re.search(r"\b" + re.escape(name) + r"\b", private_text)
        ):
            errors.append(f"{artifact.name}: externally linked symbol absent from public inventory/private declarations: {name}")
    subprocess.run(["nm", "-u", str(artifact)], check=True)
work = d / "build/ci-headers"
src = work / "all-objects.c"
src.write_text("int main(void) { return 0; }\n")
exe = work / "all-objects"
extra = ["-lsqlite3"] if lib == "libdldb89" else ["-lutil"] if lib == "librepl89" else []
subprocess.run([os.environ["CC"], str(src), "-Wl,--whole-archive", *map(str, own),
                "-Wl,--no-whole-archive", *map(str, (p for p in paths if p not in own)),
                "-Wl,--no-undefined", "-Wl,-z,defs", *extra, "-lm", "-o", str(exe)], check=True)
dynamic = subprocess.check_output(["readelf", "-d", str(exe)], text=True)
print(dynamic)
needed = set(re.findall(r"\(NEEDED\).*?\[([^]]+)\]", dynamic))
# Direct runtime dependencies of the whole-archive fixture, not every package
# present on the runner. Sibling libraries are explicitly linked statically.
allowed = {"libc.so.6", "libm.so.6", "libgcc_s.so.1"}
if lib == "libdldb89":
    allowed.add("libsqlite3.so.0")
if lib == "librepl89":
    allowed.add("libutil.so.1")
if needed - allowed:
    errors.append("Unexpected dynamic dependencies: " + ", ".join(sorted(needed - allowed)))
subprocess.run([str(exe)], check=True)
if errors:
    raise SystemExit("\n".join(errors))
