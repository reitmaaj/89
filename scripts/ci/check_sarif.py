"""Fail closed on missing, invalid or nonempty CodeQL SARIF results."""
import json
from pathlib import Path
import sys

def check(directory):
    files = sorted(Path(directory).rglob("*.sarif"))
    if not files:
        raise ValueError("no SARIF reports")
    findings = 0
    for path in files:
        report = json.loads(path.read_text(encoding="utf-8"))
        if report.get("version") != "2.1.0" or not report.get("runs"):
            raise ValueError(f"{path}: missing or invalid SARIF runs")
        for run in report["runs"]:
            if any(inv.get("executionSuccessful") is False for inv in run.get("invocations", [])):
                raise ValueError(f"{path}: analysis invocation failed")
            results = run.get("results", [])
            for result in results:
                findings += 1
                location = next(iter(result.get("locations", [])), {})
                physical = location.get("physicalLocation", {})
                uri = physical.get("artifactLocation", {}).get("uri", "?")
                line = physical.get("region", {}).get("startLine", "?")
                print(f"{path.name}: {uri}:{line}: {result.get('ruleId', '?')}: "
                      f"{result.get('message', {}).get('text', '')}")
    return findings

if __name__ == "__main__":
    count = check(sys.argv[1])
    print(f"CodeQL findings: {count}")
    sys.exit(bool(count))
