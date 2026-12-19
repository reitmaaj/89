#!/bin/sh -eu
set -eu
# run.sh CHECK_BINARY CONFORMANCE_DIR
#
# Portable corpus checks:
#   valid/*.dl              must parse as OK
#   invalid/*.dl + .expect  must fail with the named status
#   canonical/*.dl + .out   must write exactly the expected bytes
#
# The corpus depends only on the DLX specification; CHECK_BINARY is any
# implementation that exposes `check parse FILE` and `check write FILE`.

bin="$1"
dir="$2"
fail=0

for f in "$dir"/valid/*.dl; do
    [ -e "$f" ] || continue
    got=$("$bin" parse "$f")
    if [ "$got" != "OK" ]; then
        echo "conformance: valid rejected: $f ($got)" >&2
        fail=1
    fi
done

for f in "$dir"/invalid/*.dl; do
    [ -e "$f" ] || continue
    want=$(cat "${f%.dl}.expect")
    got=$("$bin" parse "$f")
    if [ "$got" != "$want" ]; then
        echo "conformance: $f: got $got want $want" >&2
        fail=1
    fi
done

for f in "$dir"/canonical/*.dl; do
    [ -e "$f" ] || continue
    out="$f.out.actual"
    "$bin" write "$f" > "$out"
    if ! cmp -s "${f%.dl}.out" "$out"; then
        echo "conformance: canonical mismatch: $f" >&2
        diff "${f%.dl}.out" "$out" >&2 || true
        fail=1
    fi
    rm -f "$out"
done

if [ "$fail" -ne 0 ]; then
    echo "conformance: FAILED" >&2
    exit 1
fi
echo "conformance: ok"
