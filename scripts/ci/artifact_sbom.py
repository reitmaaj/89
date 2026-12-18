"""Stage actual Linux static/shared library artifacts and create a scoped SBOM."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
from urllib.parse import quote
from config import DEPS, ROOT

def run(*args):
    return subprocess.check_output(args, cwd=ROOT, text=True).strip()

def closure(lib):
    result = {lib}
    for dep in DEPS[lib]:
        result.update(closure(dep))
    return sorted(result)

def artifacts(lib):
    build = ROOT / lib / "build"
    # Explicit production archives, never test/fault/benchmark archives.
    if lib == "libcat89":
        found = [build / "libcat89.a", build / "core/libcat89.a"]
    elif lib == "libmcmc89":
        found = [build / "libmcmc89.a", build / "libmcmc89-stdlib.a",
                 build / "libmcmc89-diagnostics.a"]
    elif lib == "libpmr89":
        found = [build / "libpmr89.a", build / "libpmr89_text.a"]
    else:
        found = [build / (lib + ".a")]
    missing = [p for p in found if not p.is_file()]
    if missing:
        raise ValueError(f"{lib}: missing production archives: {missing}")
    return found

def digest(path):
    with path.open("rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()

def stage(lib, out):
    out.mkdir(parents=True, exist_ok=True)
    revision = run("git", "rev-parse", "HEAD")
    nodes = {}
    files = []
    edges = []
    for name in closure(lib):
        ref = f"{name}@{revision}"
        nodes[name] = {
            "bom-ref": ref, "type": "library", "name": name, "version": revision,
            "externalReferences": [{"type": "vcs", "url":
                f"https://github.com/reitmaaj/89/tree/{revision}/{name}"}],
        }
        for path in artifacts(name):
            rel = path.relative_to(ROOT)
            target = out / "artifacts" / rel
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(path, target)
            files.append({"bom-ref": str(rel), "type": "file",
                          "name": str(rel), "hashes": [{"alg": "SHA-256", "content": digest(path)}]})
            edges.append({"ref": str(rel), "dependsOn": []})
    packages = []
    # Record the exact distribution SQLite package, not its apparent upstream version.
    if "libdldb89" in nodes:
        package, version, arch = run("dpkg-query", "-W", "-f=${Package} ${Version} ${Architecture}", "libsqlite3-0").split()
        purl = f"pkg:deb/ubuntu/{package}@{quote(version, safe='')}?arch={arch}&distro=ubuntu-24.04"
        packages.append({"bom-ref": purl, "type": "library", "name": package,
                         "version": version, "purl": purl})
        edges.append({"ref": purl, "dependsOn": []})
    for name, node in nodes.items():
        depends = [nodes[dep]["bom-ref"] for dep in DEPS[name]]
        depends += [f["bom-ref"] for f in files if f["name"].startswith(name + "/")]
        if name == "libdldb89":
            depends += [p["bom-ref"] for p in packages]
        edges.append({"ref": node["bom-ref"], "dependsOn": sorted(depends)})
    bom = {
        "bomFormat": "CycloneDX", "specVersion": "1.5", "version": 1,
        "metadata": {"component": nodes[lib], "properties": [
            {"name": "lib89:scope", "value": "native Linux standard build; optional providers and toolchain runtime inventory excluded"}]},
        "components": [node for name, node in nodes.items() if name != lib] + packages + files,
        "dependencies": edges,
    }
    (out / f"{lib}.cdx.json").write_text(json.dumps(bom, indent=2) + "\n", encoding="utf-8")

if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("library", choices=sorted(DEPS))
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    stage(args.library, args.output)
