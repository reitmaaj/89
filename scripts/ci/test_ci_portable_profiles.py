"""Regression tests for the portable shard's complete independent execution."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


SCRIPT = Path(__file__).with_name("run_portable_profiles.sh")


class PortableProfilesTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name) / "repo"
        self.root.mkdir()
        self.output = Path(self.temp.name) / "results"
        ci = self.root / "scripts" / "ci"
        ci.mkdir(parents=True)
        shutil.copyfile(SCRIPT, ci / SCRIPT.name)
        (ci / "capture.py").write_text(
            "import subprocess, sys\n"
            "sys.exit(subprocess.call(sys.argv[2:]))\n")
        (ci / "validation_receipt.py").write_text(
            "import json, pathlib, sys\n"
            "if sys.argv[1] == 'capture':\n"
            "    pathlib.Path(sys.argv[4]).write_text('{}')\n"
            "else:\n"
            "    pathlib.Path(sys.argv[2]).write_text(json.dumps({'outcome': sys.argv[3]}))\n")
        (ci / "build.sh").write_text(
            "set -eu\n"
            "test ! -e stale-output\n"
            "touch stale-output\n"
            "test \"$4\" != \"${FAIL_MODE:-}\"\n")
        subprocess.run(["git", "init", "-q", str(self.root)], check=True)
        self.git("add", ".")
        self.git("-c", "user.name=CI", "-c", "user.email=ci@example.invalid",
                 "commit", "-qm", "fixture")

    def git(self, *args):
        return subprocess.run(["git", *args], cwd=self.root, check=True,
                              capture_output=True, text=True)

    def profiles(self, fail_mode=""):
        return subprocess.run(
            ["bash", "scripts/ci/run_portable_profiles.sh",
             "libfixture89", "gcc", "c89", str(self.output)],
            cwd=self.root, env=dict(os.environ, FAIL_MODE=fail_mode),
            capture_output=True, text=True)

    def statuses(self):
        return [(self.output / mode / "status.txt").read_text().strip()
                for mode in ("debug", "release", "sanitize")]

    def test_all_modes_execute_in_clean_worktrees(self):
        result = self.profiles()
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertEqual(self.statuses(), ["0", "0", "0"])
        self.assertFalse((self.root / "stale-output").exists())
        self.assertEqual(self.git("status", "--porcelain").stdout, "")

    def test_first_failure_does_not_skip_other_modes(self):
        result = self.profiles("debug")
        self.assertNotEqual(result.returncode, 0)
        self.assertEqual(self.statuses(), ["1", "0", "0"])

    def test_last_failure_fails_shard(self):
        result = self.profiles("sanitize")
        self.assertNotEqual(result.returncode, 0)
        self.assertEqual(self.statuses(), ["0", "0", "1"])
