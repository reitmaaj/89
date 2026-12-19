#!/bin/sh -eu
set -eu
# coverage-selftest.sh - prove the coverage gate rejects bad reports.

root="$(CDPATH='' cd -- "$(dirname -- "$0")/.." && pwd)"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM

mkdir -p "$tmp/src" "$tmp/cov"
printf 'int main(void)\n{\n    return 0;\n}\n' > "$tmp/src/foo.c"

# Missing report must fail.
if sh "$root/scripts/coverage-check.sh" "$tmp/src" "$tmp/cov" >/dev/null 2>&1; then
    echo "coverage-selftest: missing report accepted" >&2
    exit 1
fi

# Unexecuted line must fail.
printf '        #####:    1:int x;\n' > "$tmp/cov/foo.c.gcov"
if sh "$root/scripts/coverage-check.sh" "$tmp/src" "$tmp/cov" >/dev/null 2>&1; then
    echo "coverage-selftest: unexecuted line accepted" >&2
    exit 1
fi

# Unexecuted branch must fail.
printf '        1:    1:int x;\nbranch 0 never executed\n' \
    > "$tmp/cov/foo.c.gcov"
if sh "$root/scripts/coverage-check.sh" "$tmp/src" "$tmp/cov" >/dev/null 2>&1; then
    echo "coverage-selftest: unexecuted branch accepted" >&2
    exit 1
fi

# A complete report must pass.
printf '        1:    1:int x;\n' > "$tmp/cov/foo.c.gcov"
if ! sh "$root/scripts/coverage-check.sh" "$tmp/src" "$tmp/cov" >/dev/null
then
    echo "coverage-selftest: clean report rejected" >&2
    exit 1
fi

echo "coverage-selftest: ok"
