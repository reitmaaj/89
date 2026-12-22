"""Exercise the actual compiler wrapper with inert test doubles."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


class CompilerCacheTest(unittest.TestCase):
    def run_wrapper(self, mode, enabled, flags):
        with tempfile.TemporaryDirectory() as work:
            root = Path(work)
            (root / "unit.c").write_text("int main(void) { return 0; }\n")
            for name in ("compiler", "ccache"):
                path = root / name
                path.write_text("#!/bin/sh\nprintf '%s\\n' \"$0\" \"$@\" > \"$TRACE\"\n")
                path.chmod(0o755)
            env = dict(os.environ, CI_REAL_CC=str(root / "compiler"),
                       CI_STANDARD="c89", CI_MODE=mode,
                       CI_USE_CCACHE=str(int(enabled)),
                       CI_COMMAND_LOG=str(root / "commands"),
                       TRACE=str(root / "trace"),
                       PATH=str(root) + os.pathsep + os.environ["PATH"])
            script = Path(__file__).with_name("compiler.py").resolve()
            subprocess.run([sys.executable, str(script), *flags, "unit.c"],
                           cwd=root, env=env, check=True)
            invoked = (root / "trace").read_text().splitlines()
            recorded = json.loads((root / "commands").read_text())
            self.assertEqual(recorded["arguments"][0], str(root / "compiler"))
            self.assertIn("-pedantic-errors", invoked)
            self.assertIn("-std=c89", invoked)
            return Path(invoked[0]).name

    def test_only_eligible_compilations(self):
        for mode in ("debug", "release", "sanitize"):
            self.assertEqual(self.run_wrapper(mode, True, ["-c"]), "ccache")
        for mode in ("test", "fanalyzer", "lto", "coverage", "valgrind"):
            self.assertEqual(self.run_wrapper(mode, True, ["-c"]), "compiler")
        self.assertEqual(self.run_wrapper("release", False, ["-c"]), "compiler")
        self.assertEqual(self.run_wrapper("release", True, []), "compiler")
        self.assertEqual(self.run_wrapper("release", True, ["-fsyntax-only"]), "compiler")


if __name__ == "__main__":
    unittest.main()
