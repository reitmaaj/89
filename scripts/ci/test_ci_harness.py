import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from select_libraries import select, validate_inventory
from check_sarif import check
from cppcheck_gate import unresolved
from artifact_sbom import closure, digest
from config import DEPS, CI_DEPS, dependency_order
from valgrind_native import native_commands

class SelectionTest(unittest.TestCase):
    def test_dependency_order(self):
        for graph in (DEPS, CI_DEPS):
            order = dependency_order(graph)
            self.assertEqual(set(order), set(graph))
            for name, deps in graph.items():
                for dep in deps:
                    self.assertLess(order.index(dep), order.index(name))
        with self.assertRaises(ValueError):
            dependency_order({"a": ["b"]})
        with self.assertRaises(ValueError):
            dependency_order({"a": ["b"], "b": ["a"]})

    def test_inventory(self):
        validate_inventory([*DEPS, "scripts"])
        with self.assertRaises(ValueError):
            validate_inventory([*DEPS, "libnew89"])
        with self.assertRaises(ValueError):
            validate_inventory([])

    def test_isolated(self):
        self.assertEqual(select(["libcat89/src/foo.c"]), ["libcat89"])

    def test_transitive(self):
        self.assertEqual(set(select(["libunicode89/src/foo.c"])),
                         {"libunicode89", "libstring89", "libjson89",
                          "libdlx89", "libdlq89", "libdldb89", "libpmr89",
                          "libre89", "librepl89"})

    def test_optional_repl_dependent(self):
        self.assertEqual(select(["librepl89/src/repl89.c"]), ["libpmr89", "librepl89"])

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

    def test_sarif_review_exact_match(self):
        with tempfile.TemporaryDirectory() as root:
            path = Path(root) / "results.sarif"
            reviews = Path(root) / "review.json"
            reviews.write_text(json.dumps([{"rule": "cpp/path-injection",
                "uri": "cli.c", "line_hash": "hash:1", "column": "11",
                "reason": "explicit local file argument"}]))
            finding = {"ruleId": "cpp/path-injection",
                "locations": [{"physicalLocation": {
                    "artifactLocation": {"uri": "cli.c"},
                    "region": {"startLine": 10}}}],
                "partialFingerprints": {
                    "primaryLocationLineHash": "hash:1",
                    "primaryLocationStartColumnFingerprint": "11"}}
            def write_report():
                path.write_text(json.dumps({"version": "2.1.0", "runs": [
                    {"results": [finding]}]}))
            write_report()
            self.assertEqual(check(root, reviews), 0)
            finding["partialFingerprints"]["primaryLocationLineHash"] = "new:1"
            write_report()
            self.assertEqual(check(root, reviews), 1)
            finding["partialFingerprints"]["primaryLocationLineHash"] = "hash:1"
            finding["ruleId"] = "cpp/world-writable-file-creation"
            write_report()
            self.assertEqual(check(root, reviews), 1)


    def test_cppcheck_public_exports_only(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            inventory = {"libsample89": {"sample89_export"}}
            def finding(name, path, rule="unusedFunction"):
                return (f'<error id="{rule}" severity="style" '
                        f"msg=\"The function '{name}' is never used.\">"
                        f'<location file="{path}" line="1"/></error>')
            public = finding("sample89_export", "libsample89/src/api.c")
            private = finding("sample89_priv_unused", "libsample89/src/api.c")
            test = finding("sample89_export", "libsample89/test/example.c")
            other = finding("sample89_export", "libsample89/src/api.c", "nullPointer")
            report = '<results version="2"><errors>' + public + private + test + other + '</errors></results>'
            self.assertEqual(len(unresolved(report, root, inventory)), 3)
            with self.assertRaises(ValueError):
                unresolved("<results/>", root, inventory)

    def test_dependency_closure(self):
        self.assertEqual(closure("libjson89"), ["libjson89", "libstring89", "libunicode89"])
        self.assertEqual(closure("libre89"), ["libre89"])
        self.assertEqual(closure("librepl89"), ["librepl89", "libunicode89"])

    def test_valgrind_unit_discovery(self):
        with tempfile.TemporaryDirectory() as root:
            unit = Path(root) / "libjson89/test/unit"
            unit.mkdir(parents=True)
            (unit / "test_owned.c").touch()
            with patch("valgrind_native.ROOT", Path(root)):
                self.assertEqual(native_commands("libjson89"), [("./build/test_owned",)])

    def test_digest(self):
        with tempfile.TemporaryDirectory() as root:
            path = Path(root) / "data"
            path.write_bytes(b"abc")
            self.assertEqual(digest(path),
                "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad")

if __name__ == "__main__":
    unittest.main()
