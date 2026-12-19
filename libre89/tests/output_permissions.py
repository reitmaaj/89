"""New generated code must not become world-writable under a permissive umask."""
import os
from pathlib import Path
import stat
import subprocess
import sys
import tempfile


def main():
    if os.name != "posix":
        print("POSIX output-mode test not applicable on this platform")
        return
    compiler, source = map(Path, sys.argv[1:])
    with tempfile.TemporaryDirectory() as work:
        output = Path(work) / "generated.c"
        header = Path(work) / "generated.h"
        args = [str(compiler.resolve()), "--name", "perm", "--header", str(header),
                str(source.resolve()), "-o", str(output)]
        old_umask = os.umask(0)
        try:
            subprocess.run(args, check=True)
            for path in (output, header):
                assert stat.S_IMODE(path.stat().st_mode) == 0o600, path
            # Re-emission must not broaden or unexpectedly narrow the owner's
            # explicit file permissions.
            output.chmod(0o640)
            subprocess.run(args, check=True)
            assert stat.S_IMODE(output.stat().st_mode) == 0o640, output
        finally:
            os.umask(old_umask)


if __name__ == "__main__":
    main()
