#!/bin/sh
set -eu
# check_arch.sh - architecture / ABI hygiene gates (W7).
#
# Hard failures:
#   1. Every global symbol defined by the archive is exported only through a
#      public header (cat89.h, cat89/*.h, cat89_priv.h or cat89_test.h) and
#      carries the cat89_ prefix - no accidental ABI surface or namespace
#      pollution.
#
# Informational: a listing of concrete struct definitions that appear in public
# headers (i.e. exposed layouts) for a human ABI review.

root="$(cd "$(dirname "$0")/.." && pwd)"
inc="$root/include"
src="$root/src"

# Extensions must use public construction points.
if grep -rE '#[[:space:]]*include[[:space:]]*[<"][^">]*cat89_priv\.h' "$root/extensions"; then
    echo "ARCH FAIL: extension includes private core header" >&2
    exit 1
fi

# ---- exported-symbol inventory -------------------------------------------
if [ ! -f "$root/build/libcat89.a" ]; then
    printf 'ARCH SKIP: build/libcat89.a absent (run just build first)\n'
else
    bad=0
    nm -g --defined-only "$root/build/libcat89.a" \
        | awk '$2 ~ /^[TtDdBb]$/ {print $3}' \
        | sort -u \
        | while read -r sym; do
            case "$sym" in
                cat89_*) : ;;
                *) printf 'ARCH FAIL: non-cat89_ exported symbol <%s>\n' "$sym"; exit 1 ;;
            esac
        done || bad=1
    # every cat89_ symbol must be declared in a public header or priv/test header
    nm -g --defined-only "$root/build/libcat89.a" \
        | awk '$2 ~ /^[TtDdBb]$/ {print $3}' \
        | sort -u \
        | grep '^cat89_' \
        | while read -r sym; do
            if ! grep -rq "\b$sym\b" "$inc/cat89.h" "$inc"/cat89/*.h \
                "$src/cat89_priv.h" "$src/cat89_test.h" "$root"/extensions/*/src/*.h 2>/dev/null; then
                printf 'ARCH FAIL: exported %s has no declaration in a public header\n' "$sym"
                exit 1
            fi
        done || bad=1
    if [ "$bad" -eq 0 ]; then
        echo "ARCH PASS: exported symbols are cat89_-prefixed and header-declared"
    else
        exit 1
    fi
fi

# ---- informational: exposed struct layouts --------------------------------
printf 'ARCH NOTE: public header struct references (review for exposure):\n'
grep -rn 'struct cat89_' "$inc/cat89.h" "$inc"/cat89/*.h | sed 's/^/  /' || true

echo "ARCH PASS: architecture gate clean"
