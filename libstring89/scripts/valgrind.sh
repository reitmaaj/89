#!/bin/sh -eu
# valgrind.sh - run the built fast-suite binaries under valgrind memcheck.
# Degrades to a notice when valgrind is unavailable.

ROOT=$(CDPATH='' cd -- "$(dirname -- "$0")/.." && pwd)
UNICODE89=${UNICODE89:-"$ROOT/../libunicode89"}
OUT="$ROOT/build"
CC=${CC:-cc}

if ! command -v valgrind >/dev/null 2>&1; then
    echo "valgrind: UNSUPPORTED (valgrind not on PATH)"
    exit 0
fi

mkdir -p "$OUT"
set -- -std=c89 -pedantic-errors -Wall -Wextra -Werror -Wconversion \
    -Wsign-conversion -Wstrict-prototypes -Wmissing-prototypes \
    -Wold-style-definition -Wundef -Wshadow -Wformat=2 -Wno-long-long

for t in "$ROOT"/test/smoke.c "$ROOT"/test/unit/test_*.c \
    "$ROOT"/test/fault/test_*.c "$ROOT"/test/model/test_*.c; do
    [ -e "$t" ] || continue
    name=$(basename "$t" .c)
    "$CC" "$@" -Wno-unused-function -I"$ROOT/include" -I"$UNICODE89/include" \
        -I"$ROOT/src" -I"$ROOT/test/support" -o "$OUT/$name" "$t" \
        "$ROOT/test/support/string89_test.c" "$OUT/libstring89.a" \
        "$UNICODE89/build/libunicode89.a"
    valgrind --error-exitcode=1 --leak-check=full --quiet "$OUT/$name"
done
echo "valgrind: ok"
