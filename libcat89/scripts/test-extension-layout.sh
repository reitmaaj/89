#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
resolve() {
    awk -v profile="$1" -v requested="${2:-}" -f scripts/resolve-extensions.awk "$3"
}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
cat > "$tmp/good" <<'EOF'
a standard b
b standard
c optional a
d standard b
EOF
test "$(resolve standard "" "$tmp/good")" = "$(printf 'b\na\nd')"
test "$(resolve full "" "$tmp/good")" = "$(printf 'b\na\nc\nd')"
test "$(resolve selected "c d c" "$tmp/good")" = "$(printf 'b\na\nc\nd')"
if resolve selected unknown "$tmp/good" >/dev/null 2>&1; then
    exit 1
fi
printf 'a standard b\nb standard a\n' > "$tmp/cycle"
if resolve standard "" "$tmp/cycle" >/dev/null 2>&1; then
    exit 1
fi
printf 'a standard missing\n' > "$tmp/missing"
if resolve standard "" "$tmp/missing" >/dev/null 2>&1; then
    exit 1
fi
printf 'a standard\na optional\n' > "$tmp/duplicate"
if resolve standard "" "$tmp/duplicate" >/dev/null 2>&1; then
    exit 1
fi
printf 'a invalid\n' > "$tmp/bad-profile"
if resolve standard "" "$tmp/bad-profile" >/dev/null 2>&1; then
    exit 1
fi
sh scripts/source-files core > "$tmp/core"
sh scripts/source-files foundation > "$tmp/foundation"
sh scripts/source-files standard > "$tmp/standard"
sh scripts/source-files selected span > "$tmp/span"
if grep -q '^extensions/' "$tmp/core" "$tmp/foundation"; then
    exit 1
fi
grep -q '^extensions/finite/' "$tmp/span"
grep -q '^extensions/shape/' "$tmp/span"
grep -q '^extensions/finset/' "$tmp/span"
grep -q '^extensions/span/' "$tmp/span"
if grep -q '^extensions/free/' "$tmp/span"; then
    exit 1
fi
if [ "$(sort "$tmp/standard" | uniq -d | wc -l)" -ne 0 ]; then
    exit 1
fi
if grep -rE '#[[:space:]]*include[[:space:]]*[<"][^">]*cat89_priv\.h' extensions; then
    exit 1
fi
echo "extension layout and dependency resolution: PASS"
