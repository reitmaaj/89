"""Run explicitly selected native tests under Memcheck, retaining real arguments."""
import subprocess
import sys
from config import ROOT, DEPS

FLAGS = ["valgrind", "--leak-check=full", "--show-leak-kinds=all",
         "--errors-for-leak-kinds=definite,indirect,possible", "--error-exitcode=1"]

def native_commands(lib):
    d = ROOT / lib
    smoke = {
        "libcat89": ["smoke", "core/test_extension"],
        "libdatalog89": ["smoke"],
        "libdldb89": ["smoke", "reject"],
        "libdlq89": ["smoke", "syntax", "failure", "typed"],
        "libdlx89": ["smoke", "test_fault", "test_fault_alloc", "test_fuzz"],
        "libjson89": [],
        "libmcmc89": ["test_core", "test_stdlib", "test_diagnostics"],
        "libpmr89": ["test_pmr89", "test_text", "test_text_fault"],
        "libre89": ["test", "private-test", "cxx"],
        "librepl89": ["test"],
        "libstring89": ["smoke", "guard"],
        "libunicode89": ["test"],
    }
    names = list(smoke[lib])
    # The native recipes execute each unit binary with no arguments.
    if lib in {"libcat89", "libdatalog89", "libdlx89", "libjson89", "libstring89"}:
        names += [p.stem for p in sorted((d / "test/unit").glob("test_*.c"))]
    commands = [(f"./build/{name}",) for name in dict.fromkeys(names)]
    if not commands:
        raise ValueError(f"{lib}: no native Valgrind tests")
    return commands

def main(lib):
    if lib not in DEPS:
        raise ValueError(lib)
    commands = native_commands(lib)
    for command in commands:
        print("Memcheck:", *command, flush=True)
        subprocess.run([*FLAGS, *command], cwd=ROOT / lib, check=True)

if __name__ == "__main__":
    main(sys.argv[1])
