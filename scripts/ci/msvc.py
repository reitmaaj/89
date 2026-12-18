#!/usr/bin/env python3
"""MSVC default/C17 portability gate: compile public-library sources, archive, link, run."""
import os
from pathlib import Path
import subprocess
import sys
from config import ROOT, DEPS, SMOKE, includes, source_files

lib = sys.argv[1]
mode = sys.argv[2]
if mode not in ("default", "c17"):
    raise SystemExit("expected default or c17")
cflags = ["/TC"] + (["/std:c17", "/Zc:__STDC__"] if mode == "c17" else [])
work = ROOT / ".ci-results" / lib / ("msvc-" + mode)
work.mkdir(parents=True, exist_ok=True)
built = {}
sqlite = Path(os.environ.get("VCPKG_INSTALLATION_ROOT", "C:/vcpkg")) / "installed/x64-windows"
if lib == "libdldb89":
    os.environ["PATH"] = str(sqlite / "bin") + os.pathsep + os.environ["PATH"]
    assert (sqlite / "include/sqlite3.h").exists()
subprocess.run(["cl"], check=False)
def run(args):
    print(" ".join(map(str, args)), flush=True)
    subprocess.run(list(map(str, args)), check=True, cwd=work)

def inc_args(name):
    flags = ["/I" + str(p) for p in includes(name)] + ["/I" + str(ROOT / name / "src")]
    if name == "libdldb89":
        flags.append("/I" + str(sqlite / "include"))
    return flags

def build(name):
    if name in built:
        return
    for dep in DEPS[name]:
        build(dep)
    objects = []
    for i, p in enumerate(source_files(name)):
        obj = work / f"{name}-{i}.obj"
        run(["cl", "/nologo", "/W4", "/WX", *cflags,
             "/D_CRT_SECURE_NO_WARNINGS", *inc_args(name), "/c", p, "/Fo" + str(obj)])
        objects.append(obj)
    archive = work / (name + ".lib")
    run(["lib", "/nologo", "/OUT:" + str(archive), *objects])
    built[name] = archive

build(lib)
links = [built[lib], *(built[dep] for dep in DEPS[lib])]
if lib == "libdldb89":
    links.append(sqlite / "lib/sqlite3.lib")
headers = sorted((ROOT / lib / "include").rglob("*.h"))
for language, flags in [("c", cflags),
                        ("cpp", ["/TP", "/std:c++latest", "/EHsc", "/Zc:__cplusplus"])]:
    for i, header in enumerate(headers):
        rel = header.relative_to(ROOT / lib / "include").as_posix()
        src = work / f"header-{i}.{language}"
        src.write_text(f"#include <{rel}>\nint main(void) {{ return 0; }}\n")
        run(["cl", "/nologo", "/W4", "/WX", *flags, *inc_args(lib), "/c", src, "/Fo" + str(work / "header.obj")])
    src = work / f"smoke.{language}"
    src.write_text(f"#include <{lib[3:]}.h>\nint main(void) {{ {SMOKE[lib]} }}\n")
    exe = work / f"smoke-{language}.exe"
    run(["cl", "/nologo", "/W4", "/WX", *flags, *inc_args(lib), src, *links, "/Fe" + str(exe)])
    run([exe])
