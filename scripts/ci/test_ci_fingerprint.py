import unittest

from fingerprint import fingerprint


class FingerprintTest(unittest.TestCase):
    def setUp(self):
        self.graph = {"liba89": [], "libb89": ["liba89"], "libc89": []}
        self.inputs = {
            "liba89/src/a.c": ("100644", "blob", "a"),
            "libb89/test/b.c": ("100644", "blob", "b"),
            "libc89/include/c.h": ("100644", "blob", "c"),
            "scripts/ci/build.sh": ("100755", "blob", "d"),
        }

    def key(self, library, entries=None, profile=""):
        return fingerprint(self.inputs if entries is None else entries,
                           library, profile, self.graph)

    def test_dependency_changes(self):
        changed = dict(self.inputs, **{"liba89/src/a.c": ("100644", "blob", "x")})
        self.assertNotEqual(self.key("liba89"), self.key("liba89", changed))
        self.assertNotEqual(self.key("libb89"), self.key("libb89", changed))
        self.assertEqual(self.key("libc89"), self.key("libc89", changed))

    def test_shared_and_unknown(self):
        for path in ("scripts/ci/build.sh", "libunknown89/src/file.c"):
            changed = dict(self.inputs, **{path: ("100644", "blob", "x")})
            for library in self.graph:
                self.assertNotEqual(self.key(library), self.key(library, changed))

    def test_mode_rename_deletion_and_profile(self):
        for path in ("liba89/src/a.c",):
            changed = dict(self.inputs)
            del changed[path]
            self.assertNotEqual(self.key("libb89"), self.key("libb89", changed))
            changed["liba89/src/renamed.c"] = self.inputs[path]
            self.assertNotEqual(self.key("libb89"), self.key("libb89", changed))
            changed = dict(self.inputs, **{path: ("100755", "blob", "a")})
            self.assertNotEqual(self.key("libb89"), self.key("libb89", changed))
        self.assertNotEqual(self.key("libb89", profile="c89"),
                            self.key("libb89", profile="c23"))

    def test_order_and_unrelated_paths(self):
        reversed_inputs = dict(reversed(list(self.inputs.items())))
        self.assertEqual(self.key("libb89"), self.key("libb89", reversed_inputs))
        self.assertNotEqual(self.key("libb89"), self.key("libc89"))


if __name__ == "__main__":
    unittest.main()
