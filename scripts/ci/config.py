"""Monorepo library build/link profiles. Order matters for static linking."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DEPS = {
    "libcat89": [],
    "libdatalog89": [],
    "libdldb89": ["libdlx89", "libdlq89", "libdatalog89", "libunicode89"],
    "libdlq89": ["libunicode89"],
    "libdlx89": ["libunicode89"],
    "libjson89": ["libstring89", "libunicode89"],
    "libmcmc89": [],
    "libpmr89": ["libstring89", "libunicode89"],
    "libre89": [],
    "librepl89": ["libunicode89"],
    "libstring89": ["libunicode89"],
    "libunicode89": [],
}
# Additional dependencies exercised by CI, not by the default archives.
CI_DEPS = {name: list(deps) for name, deps in DEPS.items()}
CI_DEPS["libre89"].append("libunicode89")
CI_DEPS["libpmr89"].append("librepl89")
def dependency_order(graph):
    """Return prerequisites before dependents; reject unknown edges and cycles."""
    done = set()
    active = set()
    order = []

    def visit(name):
        if name in active:
            raise ValueError(f"dependency cycle at {name}")
        if name in done:
            return
        if name not in graph:
            raise ValueError(f"unknown dependency {name}")
        active.add(name)
        for dep in graph[name]:
            visit(dep)
        active.remove(name)
        done.add(name)
        order.append(name)

    for name in sorted(graph):
        visit(name)
    return order


dependency_order(DEPS)
dependency_order(CI_DEPS)

# A real C call / reference in both C and C++ ensures the archive is linked.
SMOKE = {
    "libcat89": "return cat89_status_name((cat89_status)0) ? 0 : 1;",
    "libdatalog89": "return datalog89_status_name((datalog89_status)0) ? 0 : 1;",
    "libdldb89": "return dldb89_status_name((dldb89_status)0) ? 0 : 1;",
    "libdlq89": "return dlq89_status_name((dlq89_status)0) ? 0 : 1;",
    "libdlx89": "return dlx89_status_name((dlx89_status)0) ? 0 : 1;",
    "libjson89": "return json89_status_name((json89_status)0) ? 0 : 1;",
    "libmcmc89": "return mcmc89_finite(1.0) ? 0 : 1;",
    "libpmr89": "pmr89_state *state = 0; pmr89_state_free(state); return 0;",
    "libre89": 're89_pattern p = {"a", 1}; re89_program *r = re89_compile(&p, 1, 0, 0); if (!r) return 1; re89_program_free(r); return 0;',
    "librepl89": "return repl89_status_name(REPL89_OK) ? 0 : 1;",
    "libstring89": "return string89_status_name((string89_status)0) ? 0 : 1;",
    "libunicode89": "return unicode89_unicode_version() ? 0 : 1;",
}
def archives(lib):
    return [ROOT / x / "build" / (x + ".a") for x in [lib] + DEPS[lib]]

def includes(lib):
    return [ROOT / x / "include" for x in [lib] + DEPS[lib]]

def source_files(lib):
    d = ROOT / lib
    if lib == "libcat89":
        import os
        import shutil
        import subprocess
        bash = "bash"
        if os.name == "nt":
            # Use Git for Windows, not the Windows/WSL bash launcher.
            git = shutil.which("git")
            if git is None:
                raise RuntimeError("Git for Windows not found")
            bash = Path(git).resolve().parent.parent / "bin/bash.exe"
            if not bash.is_file():
                raise RuntimeError(f"Git Bash not found: {bash}")
        files = subprocess.check_output([str(bash), "scripts/source-files", "standard"],
                                        cwd=d, text=True).splitlines()
        return [d / p for p in files if p.endswith(".c")]
    if lib == "libmcmc89":
        return sorted(d.glob("core/*.c")) + sorted(d.glob("stdlib/*.c")) + sorted(d.glob("extensions/diagnostics/*.c"))
    excluded = {"datalog89_test.c", "json89_main.c"}
    return sorted(p for p in (d / "src").glob("*.c") if p.name not in excluded)
