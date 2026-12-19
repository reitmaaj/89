import tempfile
import json
import unittest
from pathlib import Path
from equivalence_manifest import expected_configurations, read_reports


class EquivalenceManifestTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        for profile in expected_configurations():
            directory = self.root / "-".join(profile)
            directory.mkdir()
            (directory / "status.txt").write_text("host=0 container=0\n")
            (directory / "inventory.txt").write_text(
                "Equivalent normalized compile-command inventories\n")
            (directory / "host-root.txt").write_text("/tmp/host\n")
            for side, root in (("host", "/tmp/host"), ("container", "/work")):
                record = {"directory": root, "file": root + "/x.c",
                          "arguments": ["/usr/bin/gcc-14", "-c", "x.c"]}
                (directory / (side + "-commands.json")).write_text(json.dumps([record]))
        self.first = next(self.root.iterdir())

    def test_complete_inventory(self):
        expected, observed = read_reports(self.root)
        self.assertEqual(len(expected), 132)
        self.assertEqual(set(expected), set(observed))

    def test_missing_result_rejected(self):
        (self.first / "status.txt").unlink()
        with self.assertRaises(ValueError):
            read_reports(self.root)

    def test_failure_rejected(self):
        (self.first / "status.txt").write_text("host=0 container=1\n")
        with self.assertRaises(ValueError):
            read_reports(self.root)

    def test_duplicate_rejected(self):
        import shutil
        shutil.copytree(self.first, self.root / "other" / self.first.name)
        with self.assertRaises(ValueError):
            read_reports(self.root)

    def test_recomputed_inventory_mismatch_rejected(self):
        record = {"directory": "/work", "file": "/work/x.c",
                  "arguments": ["/usr/bin/gcc-14", "-c", "-DOTHER=1", "x.c"]}
        (self.first / "container-commands.json").write_text(json.dumps([record]))
        with self.assertRaises(ValueError):
            read_reports(self.root)

    def test_no_inventory_comparison_rejected(self):
        (self.first / "inventory.txt").write_text("Mismatch")
        with self.assertRaises(ValueError):
            read_reports(self.root)
