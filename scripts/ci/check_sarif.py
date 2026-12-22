"""Reject missing, invalid, or unresolved CodeQL SARIF findings."""
import json
from pathlib import Path
import sys

def review_key(rule, uri, line_hash, column):
    return rule, uri, line_hash, column


def load_reviews(path):
    reviews = {}
    for entry in json.loads(Path(path).read_text(encoding="utf-8")):
        key = review_key(entry["rule"], entry["uri"], entry["line_hash"], entry["column"])
        if key in reviews or not all(key) or not entry["reason"].strip():
            raise ValueError(f"invalid or duplicate CodeQL review: {entry}")
        reviews[key] = entry["reason"]
    return reviews


def check(directory, review_path=None):
    if review_path is None:
        review_path = Path(__file__).with_name("codeql-reviewed.json")
    reviews = load_reviews(review_path)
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
                location = next(iter(result.get("locations", [])), {})
                physical = location.get("physicalLocation", {})
                uri = physical.get("artifactLocation", {}).get("uri", "?")
                line = physical.get("region", {}).get("startLine", "?")
                fingerprints = result.get("partialFingerprints", {})
                key = review_key(result.get("ruleId"), uri,
                                 fingerprints.get("primaryLocationLineHash"),
                                 fingerprints.get("primaryLocationStartColumnFingerprint"))
                if key in reviews:
                    print(f"REVIEWED {uri}:{line}: {key[0]}: {reviews[key]}")
                    continue
                findings += 1
                print(f"{path.name}: {uri}:{line}: {result.get('ruleId', '?')}: "
                      f"{result.get('message', {}).get('text', '')}")
    return findings

if __name__ == "__main__":
    count = check(sys.argv[1])
    print(f"Unresolved CodeQL findings: {count}")
    sys.exit(bool(count))
