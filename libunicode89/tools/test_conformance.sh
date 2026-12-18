#!/bin/sh
# The tools must accept valid rows, reject malformed data rather than skip it,
# and never mistake a failed or crashed process for a valid conformance report.
set -eu
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT HUP INT TERM
norm=./build/conformance_norm
grapheme=./build/conformance_grapheme

expect_bad()
{
    tool=$1
    row=$2
    printf '%s\n' "$row" > "$dir/input"
    rc=0
    "$tool" "$dir/input" > "$dir/out" 2> "$dir/err" || rc=$?
    if [ "$rc" -ne 1 ] || grep -E 'AddressSanitizer|runtime error:' "$dir/err"
    then
        printf 'unexpected exit %s for %s: %s\n' "$rc" "$tool" "$row" >&2
        cat "$dir/out" "$dir/err" >&2
        exit 1
    fi
}

printf '0041;0041;0041;0041;0041; # legal row\n' > "$dir/input"
"$norm" "$dir/input"
printf '÷ 0041 ÷ # legal row\n' > "$dir/input"
"$grapheme" "$dir/input"

expect_bad "$norm" '0041;0041;0041;0041;'
expect_bad "$norm" '0041;0041;0041;0041;0041;0041;'
expect_bad "$norm" 'xyz;0041;0041;0041;0041;'
expect_bad "$norm" 'D800;D800;D800;D800;D800;'
expect_bad "$norm" '110000;110000;110000;110000;110000;'
expect_bad "$norm" '100000000000000000000;0041;0041;0041;0041;'
expect_bad "$grapheme" '÷'
expect_bad "$grapheme" '÷ 0041 ÷ 0042'
expect_bad "$grapheme" '÷ 0041 ÷ ÷'
expect_bad "$grapheme" '÷ 0041'
expect_bad "$grapheme" '÷ 0041 ×'
expect_bad "$grapheme" '÷ 0041junk ÷'
expect_bad "$grapheme" '÷ D800 ÷'
expect_bad "$grapheme" '÷ 110000 ÷'
expect_bad "$grapheme" '× 0041 ÷'
printf '%s\n' 'Conformance parser regression tests passed'
