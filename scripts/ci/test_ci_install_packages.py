import os
from pathlib import Path
import subprocess
import tempfile
import unittest


class InstallPackagesTest(unittest.TestCase):
    def run_install(self, event, installed, fail_first=False, fail_always=False,
                    packages=("gcc-14",), partial=False, remain_missing=False):
        with tempfile.TemporaryDirectory() as work:
            root = Path(work)
            scripts = {
                "dpkg-query": 'case "$*" in *Status*) if [ "$INSTALLED" = yes ] || { [ "$PARTIAL" = yes ] && [ "$3" = gcc-14 ]; } || { [ -f "$CONFIGURED" ] && [ "$REMAIN_MISSING" = no ]; }; then printf "install ok installed"; else exit 1; fi;; *) echo "$*";; esac',
                "sudo": 'echo "$*" >> "$CALLS"; if [ "$FAIL_ALWAYS" = yes ]; then exit 1; fi; if [ "$FAIL_FIRST" = yes ] && [ ! -f "$ATTEMPT" ]; then touch "$ATTEMPT"; exit 1; fi; case "$*" in *--no-download*) touch "$CONFIGURED";; esac; exit 0',
                "sleep": "exit 0",
            }
            for name, script in scripts.items():
                path = root / name
                path.write_text("#!/bin/sh\n" + script + "\n")
                path.chmod(0o755)
            calls = root / "calls"
            env = dict(os.environ, PATH=work + os.pathsep + os.environ["PATH"],
                       GITHUB_EVENT_NAME=event, INSTALLED="yes" if installed else "no",
                       PARTIAL="yes" if partial else "no",
                       REMAIN_MISSING="yes" if remain_missing else "no",
                       CONFIGURED=str(root / "configured"),
                       CALLS=str(calls), ATTEMPT=str(root / "attempt"),
                       FAIL_FIRST="yes" if fail_first else "no",
                       FAIL_ALWAYS="yes" if fail_always else "no")
            script = Path(__file__).with_name("install_packages.sh")
            result = subprocess.run(["sh", str(script), *packages], env=env,
                                    capture_output=True, text=True)
            return result, calls.read_text().splitlines() if calls.exists() else []

    def test_installed_pr_uses_no_network(self):
        result, calls = self.run_install("pull_request", True)
        self.assertEqual(result.returncode, 0)
        self.assertEqual(calls, [])

    def test_full_ci_refreshes_even_installed_packages(self):
        result, calls = self.run_install("schedule", True)
        self.assertEqual(result.returncode, 0)
        self.assertEqual(len(calls), 3)
        self.assertIn("APT::Update::Error-Mode=any update", calls[0])
        self.assertIn("install --download-only -y gcc-14", calls[1])
        self.assertIn("install --no-download -y gcc-14", calls[2])

    def test_pr_fetches_missing_packages_without_requesting_compiler_upgrade(self):
        result, calls = self.run_install("pull_request", False,
                                         packages=("gcc-14", "valgrind", "gcovr"),
                                         partial=True)
        self.assertEqual(result.returncode, 0)
        self.assertEqual(len(calls), 3)
        self.assertIn("APT::Update::Error-Mode=any update", calls[0])
        self.assertIn("install --download-only -y valgrind gcovr", calls[1])
        self.assertIn("install --no-download -y valgrind gcovr", calls[2])
        self.assertTrue(all("gcc-14" not in call for call in calls))

    def test_transient_update_failure_retries(self):
        result, calls = self.run_install("pull_request", False, fail_first=True)
        self.assertEqual(result.returncode, 0)
        self.assertEqual(len(calls), 4)
        self.assertIn("APT::Update::Error-Mode=any update", calls[0])
        self.assertIn("APT::Update::Error-Mode=any update", calls[1])
        self.assertIn("--download-only", calls[2])
        self.assertIn("--no-download", calls[3])

    def test_persistent_failure_remains_fatal(self):
        result, calls = self.run_install("pull_request", False, fail_always=True)
        self.assertNotEqual(result.returncode, 0)
        self.assertEqual(len(calls), 2)
        self.assertTrue(all("--no-download" not in call for call in calls))

    def test_incomplete_package_inventory_remains_fatal(self):
        result, calls = self.run_install("pull_request", False, remain_missing=True)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("Missing required package", result.stderr)
