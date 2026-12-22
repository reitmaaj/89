#!/bin/sh -eu
set -eu
# run.sh CHECK_BINARY EXAMPLES_DIR
#
# For each NNNN-*.dl: parse must be OK, the canonical writer must reproduce
# the checked-in NNNN-*.canon byte for byte, and writing that canonical form
# again must be idempotent.

bin="$1"
dir="$2"
fail=0

for f in "$dir"/*.dl; do
    [ -e "$f" ] || continue
    base="${f%.dl}"
    got=$("$bin" parse "$f")
    if [ "$got" != "OK" ]; then
        echo "examples: rejected: $f ($got)" >&2
        fail=1
        continue
    fi
    "$bin" write "$f" > "$base.canon.actual"
    if ! cmp -s "$base.canon" "$base.canon.actual"; then
        echo "examples: canonical mismatch: $f" >&2
        diff "$base.canon" "$base.canon.actual" >&2 || true
        fail=1
    fi
    rm -f "$base.canon.actual"
    "$bin" write "$base.canon" > "$base.canon2.actual"
    if ! cmp -s "$base.canon" "$base.canon2.actual"; then
        echo "examples: not idempotent: $f" >&2
        fail=1
    fi
    rm -f "$base.canon2.actual"
done

if [ "$fail" -ne 0 ]; then
    echo "examples: FAILED" >&2
    exit 1
fi
echo "examples: ok"
