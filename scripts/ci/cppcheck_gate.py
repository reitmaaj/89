#!/usr/bin/env python3
"""Run Cppcheck; do not mistake uncalled public library exports for dead code."""
import json
import re
import subprocess
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
UNUSED = re.compile(r"The function '([A-Za-z_][A-Za-z_0-9]*)' is never used\.")


def public_export(finding, root, inventories):
    if finding.get("id") != "unusedFunction":
        return False
    match = UNUSED.fullmatch(finding.get("msg", ""))
    location = finding.find("location")
    if match is None or location is None or not location.get("file"):
        return False
    try:
        path = (root / location.get("file")).resolve().relative_to(root)
    except ValueError:
        return False
    if len(path.parts) < 3 or path.parts[0] not in inventories:
        return False
    # Public inventory exceptions apply only to maintained implementation
    # files, never to tests, examples, generated code, or private functions.
    impl = path.parts[1] in ("src", "core", "stdlib") or (
        path.parts[1] == "extensions" and len(path.parts) >= 5
        and path.parts[3] == "src"
    )
    return impl and path.suffix == ".c" and match[1] in inventories[path.parts[0]]


def unresolved(report, root, inventories):
    xml = ET.fromstring(report)
    if xml.tag != "results" or xml.get("version") != "2" or xml.find("errors") is None:
        raise ValueError("invalid Cppcheck XML report")
    failures = []
    for finding in xml.findall("./errors/error"):
        if public_export(finding, root, inventories):
            print("REVIEWED public export:", finding.get("msg"))
        elif finding.get("id") == "checkersReport" and finding.get("severity") == "information":
            print("Cppcheck inventory:", finding.get("msg"))
        else:
            failures.append(finding)
    return failures



def target_float_definitions(db):
    """Use the real compiler's float.h constants for the RNG platform guard.

    Cppcheck's synthetic platform model does not consistently expand float.h,
    which made it explore an impossible #error alternative. Never invent
    target characteristics or suppress preprocessor errors.
    """
    entries = json.loads(db.read_text())
    definitions = set()
    for entry in entries:
        if not Path(entry["file"]).as_posix().endswith("/libmcmc89/stdlib/rng.c"):
            continue
        compiler, *arguments = entry["arguments"]
        target = [a for a in arguments if a.startswith(("-std=", "-m", "--target="))]
        result = subprocess.run(
            [compiler, *target, "-E", "-P", "-x", "c", "-"],
            input="#include <float.h>\nCI_RADIX FLT_RADIX\nCI_MANT DBL_MANT_DIG\n",
            text=True, capture_output=True, check=True, cwd=entry["directory"],
        )
        radix = re.search(r"^CI_RADIX ([0-9]+)$", result.stdout, re.M)
        mantissa = re.search(r"^CI_MANT ([0-9]+)$", result.stdout, re.M)
        if radix is None or mantissa is None:
            raise ValueError("could not determine the real target float.h values")
        definitions.add((radix[1], mantissa[1]))
    if len(definitions) > 1:
        raise ValueError("mixed floating-point targets in Cppcheck compilation database")
    if not definitions:
        return []
    radix, mantissa = definitions.pop()
    return [f"-DFLT_RADIX={radix}", f"-DDBL_MANT_DIG={mantissa}"]

def main():
    db = Path(sys.argv[1]).resolve()
    report = db.with_name("cppcheck.xml")
    inventories = {p.stem: set(p.read_text().split())
                   for p in (ROOT / "scripts/ci/symbols").glob("*.txt")}
    if not inventories:
        raise ValueError("missing public symbol inventories")
    result = subprocess.run(
        ["cppcheck", "--project=" + str(db), "--enable=all", "--inconclusive",
         "--platform=unix64", "--suppress=missingIncludeSystem",
         *target_float_definitions(db),
         "--xml", "--xml-version=2", "--error-exitcode=42"],
        cwd=ROOT, stderr=subprocess.PIPE, check=False,
    )
    report.write_bytes(result.stderr)
    print(result.stderr.decode("utf-8", errors="replace"), file=sys.stderr)
    # Reserve 42 for reported defects; all operational failures block CI.
    if result.returncode not in (0, 42):
        return 1
    failures = unresolved(result.stderr, ROOT, inventories)
    print(f"Unresolved Cppcheck findings: {len(failures)}")
    if result.returncode == 42 and not failures:
        # Only known public exports and informational inventory metadata
        # can survive this path. Invalid/missing XML fails above.
        if not ET.fromstring(result.stderr).findall("./errors/error"):
            return 1
    return int(bool(failures))


if __name__ == "__main__":
    sys.exit(main())
