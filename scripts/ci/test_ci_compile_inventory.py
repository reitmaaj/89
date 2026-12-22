import json
from pathlib import Path
import tempfile
import unittest
from compare_compile_inventory import inventory


class CompileInventoryTest(unittest.TestCase):
    def setUp(self):
        self.work = tempfile.TemporaryDirectory()
        self.addCleanup(self.work.cleanup)
        self.file = Path(self.work.name) / "compile_commands.json"

    def record(self, root, flag="-std=c89"):
        return {"directory": root + "/libx89", "file": root + "/libx89/a.c",
                "arguments": ["/usr/bin/gcc-14", flag, "-I" + root + "/include", "-c", "a.c"]}

    def write(self, records):
        self.file.write_text(json.dumps(records))
        return self.file

    def test_root_normalization_and_duplicates(self):
        source = self.record("/tmp/host")
        host = inventory(self.write([source, source]), "/tmp/host")
        container = inventory(self.write([self.record("/work")]), "/work")
        self.assertEqual(host, container)

    def test_different_configuration(self):
        host = inventory(self.write([self.record("/tmp/host")]), "/tmp/host")
        container = inventory(self.write([self.record("/work", "-std=c23")]), "/work")
        self.assertNotEqual(host, container)

    def test_empty_database_rejected(self):
        with self.assertRaises(ValueError):
            inventory(self.write([]), "/work")
