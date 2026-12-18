import json
from pathlib import Path
import tempfile
import unittest

from select_libraries import select
from check_sarif import check
from artifact_sbom import closure, digest
from config import DEPS

class SelectionTest(unittest.TestCase):
    def test_isolated(self):
        self.assertEqual(select(["libcat89/src/foo.c"]), ["libcat89"])

    def test_transitive(self):
        self.assertEqual(set(select(["libunicode89/src/foo.c"])),
                         {"libunicode89", "libstring89", "libjson89",
                          "libdlx89", "libdlq89", "libdldb89", "libpmr89"})

    def test_shared_and_empty(self):
        self.assertEqual(select(["scripts/ci/build.sh"]), sorted(DEPS))
        self.assertEqual(select([]), sorted(DEPS))

    def test_deleted_or_unknown_top_level(self):
        self.assertEqual(select(["libnew89/src/example.c"]), sorted(DEPS))

class SecurityHarnessTest(unittest.TestCase):
    def test_sarif_missing(self):
        with tempfile.TemporaryDirectory() as root:
            with self.assertRaises(ValueError):
                check(root)

    def test_sarif_findings_and_failure(self):
        with tempfile.TemporaryDirectory() as root:
            path = Path(root) / "results.sarif"
            path.write_text(json.dumps({"version": "2.1.0", "runs": [{"results": []}]}))
            self.assertEqual(check(root), 0)
            path.write_text(json.dumps({"version": "2.1.0", "runs": [
                {"results": [{"ruleId": "example", "message": {"text": "test"}}]}]}))
            self.assertEqual(check(root), 1)
            path.write_text(json.dumps({"version": "2.1.0", "runs": [
                {"invocations": [{"executionSuccessful": False}]}]}))
            with self.assertRaises(ValueError):
                check(root)

    def test_dependency_closure(self):
        self.assertEqual(closure("libjson89"), ["libjson89", "libstring89", "libunicode89"])

    def test_digest(self):
        with tempfile.TemporaryDirectory() as root:
            path = Path(root) / "data"
            path.write_bytes(b"abc")
            self.assertEqual(digest(path),
                "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad")

if __name__ == "__main__":
    unittest.main()
