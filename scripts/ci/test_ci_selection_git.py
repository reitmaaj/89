"""Exercise the actual selector against tracked Git changes, not just path lists."""
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

from config import CI_DEPS


class GitSelectionTest(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.root = Path(work.name)
        scripts = self.root / "scripts" / "ci"
        scripts.mkdir(parents=True)
        for name in ("config.py", "select_libraries.py"):
            shutil.copyfile(Path(__file__).with_name(name), scripts / name)
        for name in CI_DEPS:
            path = self.root / name
            path.mkdir()
            (path / "fixture.c").write_text("/* fixture */\n")
        self.git("init", "-q")
        self.git("config", "user.email", "ci@example.invalid")
        self.git("config", "user.name", "CI fixture")
        self.git("add", ".")
        self.git("commit", "-qm", "base")
        self.base = self.git("rev-parse", "HEAD").strip()

    def git(self, *args):
        return subprocess.check_output(["git", *args], cwd=self.root, text=True)

    def commit(self):
        self.git("add", "-A")
        self.git("commit", "-qm", "candidate")

    def selection(self, *args):
        output = subprocess.check_output(
            [sys.executable, "scripts/ci/select_libraries.py", *args],
            cwd=self.root, text=True)
        values = dict(line.split("=", 1) for line in output.splitlines())
        return json.loads(values["libraries"]), values["cat"]

    def change(self, name):
        (self.root / name / "fixture.c").write_text("/* changed */\n")
        self.commit()

    def test_single_leaf_pr(self):
        self.change("libdatalog89")
        self.assertEqual(self.selection("--base", self.base),
                         (["libdatalog89"], "false"))

    def test_transitive_dependent_pr(self):
        self.change("libstring89")
        self.assertEqual(self.selection("--base", self.base),
                         (["libjson89", "libpmr89", "libstring89"], "false"))

    def test_shared_ci_change_selects_every_library(self):
        (self.root / "scripts" / "ci" / "fixture.txt").write_text("shared")
        self.commit()
        self.assertEqual(self.selection("--base", self.base),
                         (sorted(CI_DEPS), "true"))

    def test_cross_library_rename_selects_both(self):
        self.git("mv", "libdatalog89/fixture.c", "libmcmc89/renamed.c")
        self.commit()
        self.assertEqual(self.selection("--base", self.base),
                         (["libdatalog89", "libmcmc89"], "false"))

    def test_no_base_full_and_empty_diff_are_conservative(self):
        self.assertEqual(self.selection(), (sorted(CI_DEPS), "true"))
        self.assertEqual(self.selection("--base", self.base),
                         (sorted(CI_DEPS), "true"))
