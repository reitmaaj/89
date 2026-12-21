import os
from pathlib import Path
import subprocess
import tempfile
import unittest


class InstallPackagesTest(unittest.TestCase):
    def run_install(self, event, installed, fail_first=False, fail_always=False):
        with tempfile.TemporaryDirectory() as work:
            root = Path(work)
            scripts = {
                "dpkg-query": 'case "$*" in *Status*) [ "$INSTALLED" = yes ] && printf "install ok installed";; *) echo "$*";; esac',
                "sudo": 'echo "$*" >> "$CALLS"; if [ "$FAIL_ALWAYS" = yes ]; then exit 1; fi; if [ "$FAIL_FIRST" = yes ] && [ ! -f "$ATTEMPT" ]; then touch "$ATTEMPT"; exit 1; fi; exit 0',
                "sleep": "exit 0",
            }
            for name, script in scripts.items():
                path = root / name
                path.write_text("#!/bin/sh\n" + script + "\n")
                path.chmod(0o755)
            calls = root / "calls"
            env = dict(os.environ, PATH=work + os.pathsep + os.environ["PATH"],
                       GITHUB_EVENT_NAME=event, INSTALLED="yes" if installed else "no",
                       CALLS=str(calls), ATTEMPT=str(root / "attempt"),
                       FAIL_FIRST="yes" if fail_first else "no",
                       FAIL_ALWAYS="yes" if fail_always else "no")
            script = Path(__file__).with_name("install_packages.sh")
            result = subprocess.run(["sh", str(script), "gcc-14"], env=env,
                                    capture_output=True, text=True)
            return result, calls.read_text().splitlines() if calls.exists() else []

    def test_installed_pr_uses_no_network(self):
        result, calls = self.run_install("pull_request", True)
        self.assertEqual(result.returncode, 0)
        self.assertEqual(calls, [])

    def test_full_ci_refreshes_even_installed_packages(self):
        result, calls = self.run_install("schedule", True)
        self.assertEqual(result.returncode, 0)
        self.assertEqual(len(calls), 2)
        self.assertIn("APT::Update::Error-Mode=any update", calls[0])
        self.assertIn("install -y gcc-14", calls[1])

    def test_transient_update_failure_retries(self):
        result, calls = self.run_install("pull_request", False, fail_first=True)
        self.assertEqual(result.returncode, 0)
        self.assertEqual(len(calls), 3)
        self.assertEqual(calls[0], calls[1])

    def test_persistent_failure_remains_fatal(self):
        result, calls = self.run_install("pull_request", False, fail_always=True)
        self.assertNotEqual(result.returncode, 0)
        self.assertEqual(len(calls), 2)
