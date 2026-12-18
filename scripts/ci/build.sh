#!/usr/bin/env bash
# Usage: build.sh LIBRARY gcc|clang c89|c23 test|debug|release|coverage|valgrind|sanitize|lto|fanalyzer [32|64]
set -euo pipefail
lib=$1 compiler=$2 standard=$3 mode=$4
root=$(cd "$(dirname "$0")/../.." && pwd)
cd "$root"
case "$compiler" in
  gcc) realcc=${GCC:-gcc-14}; realcxx=${GXX:-g++-14};;
  clang) realcc=${CLANG:-clang-19}; realcxx=${CLANGXX:-clang++-19};;
  *) exit 2;;
esac
export CI_REAL_CC=$(command -v "$realcc") CI_REAL_CXX=$(command -v "$realcxx")
export CI_STANDARD=$standard CI_MODE=$mode CI_ARCH=${5:-64}
case "$CI_ARCH" in 32|64) ;; *) exit 2;; esac
case "$mode" in test|debug|release|coverage|valgrind|sanitize|lto|fanalyzer) ;; *) exit 2;; esac
"$CI_REAL_CC" --version
"$CI_REAL_CXX" --version
# Export an absolute executable for native recipes; intercept hardcoded tools
# (e.g. unicode89 Makefile's gcc, dlq89 header recipes' gcc and clang).
wrap=$(mktemp -d)
trap 'rm -rf "$wrap"' EXIT
cp "$root/scripts/ci/compiler.py" "$wrap/driver"
chmod +x "$wrap/driver"
for name in cc gcc clang c++ g++ clang++; do ln -s driver "$wrap/$name"; done
export PATH="$wrap:$PATH" CC="$wrap/cc" CXX="$wrap/c++"
export MAKEFLAGS="CC=$CC"
export ASAN_OPTIONS=halt_on_error=1:detect_leaks=1
export UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1
mkdir -p "$root/.ci-results/$lib"
export CI_COMMAND_LOG="$root/.ci-results/$lib/commands.jsonl"
: > "$CI_COMMAND_LOG"
cd "$lib"
set +e
case "$lib" in
  libcat89) just build test test-core bench-check ;;
  libdatalog89) just test ;;
  libdldb89) just test ;;
  libdlq89) just test ;;
  libdlx89) just test ;;
  libjson89) just lib test corpus rfc8259 ;;
  libmcmc89) make CC="$CC" STD="$standard" check ;;
  libpmr89)
    just test examples text-test text-fault text-examples &&
    printf '1\n1\n1\n0\n' | ./build/text_adventure examples/adventure.pmr
    # pmri requires non-public librepl89; deliberately excluded from phase 1.
    ;;
  libstring89) just test guard stress ;;
  libunicode89) just test conform-parser-test gendiff ;;
  *) exit 2 ;;
esac
native_status=$?
python3 "$root/scripts/ci/headers.py" "$lib"
header_status=$?
set -e
# Build a deduplicated database retaining alternate macro configurations.
python3 - "$CI_COMMAND_LOG" "$root/.ci-results/$lib/compile_commands.json" <<'PY'
import json, sys
rows = [json.loads(line) for line in open(sys.argv[1])]
assert rows, "empty compilation database"
unique = {json.dumps(row, sort_keys=True): row for row in rows}
with open(sys.argv[2], "w") as f:
    json.dump(list(unique.values()), f, indent=2)
PY
if [[ "$mode" == lto && "$native_status" == 0 && "$header_status" == 0 ]]; then
    python3 "$root/scripts/ci/structural.py" "$lib"
fi

if (( native_status != 0 || header_status != 0 )); then exit 1; fi
if [[ "$mode" == valgrind ]]; then
    python3 "$root/scripts/ci/valgrind_native.py" "$lib"
fi
