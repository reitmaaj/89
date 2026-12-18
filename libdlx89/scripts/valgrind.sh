#!/bin/sh -eu
set -eu
# valgrind.sh - run the fast suite under memcheck. Skips when valgrind is
# unavailable so a minimal environment still builds.

root="$(CDPATH='' cd -- "$(dirname -- "$0")/.." && pwd)"
out="$root/build/valgrind"
cc="${VG_CC:-cc}"
unicode="$root/../libunicode89"

if ! command -v valgrind >/dev/null 2>&1; then
    echo "valgrind: not installed; skipped"
    exit 0
fi

rm -rf "$out"
mkdir -p "$out"

set -- -std=c89 -g -O0 -I"$root/include" -I"$root/src"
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

vg() {
    valgrind --quiet --error-exitcode=1 --leak-check=full \
        --errors-for-leak-kinds=all "$@"
}

"$cc" "$@" -Wno-unused-function -o "$out/smoke" "$root/test/smoke.c" \
    "$out/libsup.a" "$out/libdlx89.a" "$unicode/build/libunicode89.a"
vg "$out/smoke"

for t in "$root"/test/unit/test_*.c "$root"/test/generated/test_*.c; do
    [ -e "$t" ] || continue
    name=$(basename "$t" .c)
    "$cc" "$@" -Wno-unused-function -o "$out/$name" "$t" "$out/libsup.a" \
        "$out/libdlx89.a" "$unicode/build/libunicode89.a"
    vg "$out/$name"
done

echo "valgrind: ok"
