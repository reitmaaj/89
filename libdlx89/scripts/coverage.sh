#!/bin/sh -eu
set -eu
# coverage.sh - require complete line and branch coverage over src/.
#
# Builds the library and the fast suites with gcov instrumentation, runs them
# (including the public-allocator fault test so allocation-failure branches are
# taken), and fails if any source line or branch arm was never executed.

root="$(CDPATH='' cd -- "$(dirname -- "$0")/.." && pwd)"
out="$root/build/cov"
cc="${COV_CC:-gcc}"
unicode="$root/../libunicode89"

rm -rf "$out"
mkdir -p "$out"

set -- -std=c89 -pedantic-errors -Wall -Wextra -Werror -Wno-long-long
set -- "$@" -O0 --coverage -I"$root/include" -I"$root/src"
set -- "$@" -I"$unicode/include" -I"$root/test/support"

for f in "$root"/src/*.c; do
    name=$(basename "$f" .c)
    "$cc" "$@" -c "$f" -o "$out/$name.o"
done
ar rcs "$out/libdlx89.a" "$out"/*.o

rm -f "$out"/sup_*.o "$out"/libsup.a
for f in "$root"/test/support/*.c; do
    name=$(basename "$f" .c)
    "$cc" "$@" -Wno-unused-function -c "$f" -o "$out/sup_$name.o"
done
ar rcs "$out/libsup.a" "$out"/sup_*.o

# Smoke, unit, generated, stress, fuzz.
"$cc" "$@" -Wno-unused-function -o "$out/smoke" "$root/test/smoke.c" \
    "$out/libsup.a" "$out/libdlx89.a" "$unicode/build/libunicode89.a"
"$out/smoke" > /dev/null

for t in "$root"/test/unit/test_*.c "$root"/test/generated/test_*.c \
    "$root"/test/stress/test_*.c; do
    [ -e "$t" ] || continue
    name=$(basename "$t" .c)
    "$cc" "$@" -Wno-unused-function -o "$out/$name" "$t" \
        "$out/libsup.a" "$out/libdlx89.a" "$unicode/build/libunicode89.a"
    "$out/$name" > /dev/null
done

"$cc" "$@" -Wno-unused-function -o "$out/test_fuzz" \
    "$root/test/fuzz/fuzz_parse.c" "$out/libsup.a" "$out/libdlx89.a" \
    "$unicode/build/libunicode89.a"
"$out/test_fuzz" > /dev/null

# Public-allocator fault injection over the instrumented objects.
"$cc" "$@" -Wno-unused-function -o "$out/test_fault_alloc" \
    "$root/test/fault/test_fault_alloc.c" "$out/libsup.a" "$out/libdlx89.a" \
    "$unicode/build/libunicode89.a"
"$out/test_fault_alloc" > /dev/null
# Test the normalization provider's error statuses via a test-only link.
"$cc" "$@" -Wno-unused-function -o "$out/test_nfc_bounds_fault" \
    "$root/test/fault/test_nfc_bounds_fault.c" "$out/libsup.a" "$out/libdlx89.a" \
    "$unicode/build/libunicode89.a"
"$out/test_nfc_bounds_fault" > /dev/null

# Whole conformance corpus through the CLI.
"$cc" "$@" -Wno-unused-function -o "$out/check" \
    "$root/test/differential/check.c" "$out/libdlx89.a" \
    "$unicode/build/libunicode89.a"
sh "$root/test/conformance/run.sh" "$out/check" "$root/test/conformance"

# Differential agreement.
python3 "$root/test/differential/diff.py" "$out/check" 300

cd "$out"
for gcno in dlx89_*.gcno; do
    [ -e "$gcno" ] || continue
    gcov -b -c "$gcno" > /dev/null 2>&1
done

sh "$root/scripts/coverage-check.sh" "$root/src" "$out"
