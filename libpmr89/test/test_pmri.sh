#!/bin/sh
# Portable batch-mode acceptance test; no terminal emulator needed.
set -eu
pmri=${1:-./build/pmri}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' 0 HUP INT TERM
cat > "$tmp/input" <<'INPUT'
coin("player"). coin("player").
coin(P), coin(P) -> ticket(P).
:options
:fire 1
:state
:rules
:options
:reset
:state
:rules
:quit
INPUT
cat > "$tmp/expected" <<'OUTPUT'
1. coin("player"), coin("player") -> ticket("player").
ticket("player").
coin(V0), coin(V0) -> ticket(V0).
No enabled transitions.
OUTPUT
"$pmri" < "$tmp/input" > "$tmp/out" 2> "$tmp/err"
diff -u "$tmp/expected" "$tmp/out"
test ! -s "$tmp/err"

# A successful mutation invalidates option numbers. A failed parse must not
# change the world or its menu. An error in batch mode returns nonzero but the
# remaining submissions still run.
cat > "$tmp/input" <<'INPUT'
coin(1). coin(2).
coin(X) -> spent(X).
:options
bad(V).
:fire 1
:state
:options
coin(3).
:fire 1
:state
:quit
INPUT
if "$pmri" < "$tmp/input" > "$tmp/out" 2> "$tmp/err"; then
    echo 'pmri accepted an erroneous batch' >&2
    exit 1
fi
grep -E '^[12]\. coin\(1\) -> spent\(1\)\.$' "$tmp/out"
grep -E '^[12]\. coin\(2\) -> spent\(2\)\.$' "$tmp/out"
first=$(sed -n 's/^1\. coin(\([12]\)) -> spent(.*$/\1/p' "$tmp/out" | head -n 1)
grep -Fx "spent($first)." "$tmp/out"
other=$((3 - first))
grep -Fx "coin($other)." "$tmp/out"
grep -Fx 'coin(3).' "$tmp/out"
grep -F 'no such option' "$tmp/err"

# A file can contain multiple lines. Separate loads share symbol identity.
cat > "$tmp/world.pmr" <<'INPUT'
ready().
coin("a").
INPUT
cat > "$tmp/laws with spaces.pmr" <<'INPUT'
ready(),
coin(P) -> done(P).
INPUT
printf ':load %s\n:options\n:fire 1\n:state\n' "$tmp/laws with spaces.pmr" |
    "$pmri" "$tmp/world.pmr" > "$tmp/out" 2> "$tmp/err"
printf '1. ready(), coin("a") -> done("a").\ndone("a").\n' > "$tmp/expected"
diff -u "$tmp/expected" "$tmp/out"
test ! -s "$tmp/err"

# Distinct competing transitions are selectable; a menu caches bindings,
# not implicit scheduling. A valid no-LHS rule works from an empty world.
printf '%s\n' '-> ready().' ':options' ':fire 1' ':state' | "$pmri" > "$tmp/out"
printf '1. -> ready().\nready().\n' > "$tmp/expected"
diff -u "$tmp/expected" "$tmp/out"

# A simultaneous conflict does not change the world or invalidate the menu.
cat > "$tmp/input" <<'INPUT'
apple(). hungry("alice"). hungry("bob").
apple(), hungry(P) -> fed(P).
:options
:fire 1 2
:state
:fire 2
:state
INPUT
if "$pmri" < "$tmp/input" > "$tmp/out" 2> "$tmp/err"; then
    echo 'pmri accepted conflicting transitions' >&2
    exit 1
fi
grep -F 'conflicting transitions' "$tmp/err"
grep -Fx 'apple().' "$tmp/out"
test "$(grep -c '^fed(' "$tmp/out")" -eq 1
# Repeated option numbers denote a multiset of simultaneous instances.
printf '%s\n' 'coin(). coin().' 'coin() -> ticket().' ':options' ':fire 1 1' ':state' | "$pmri" > "$tmp/out"
printf '1. coin() -> ticket().\nticket().\nticket().\n' > "$tmp/expected"
diff -u "$tmp/expected" "$tmp/out"

# Unicode names compare in NFC, whereas quoted values remain exact.
# Octal byte escapes keep the test independent of source file encoding.
printf 'k\303\244y("\303\244").\nka\314\210y(X) -> done(X).\n:options\n:fire 1\n:state\n' |
    "$pmri" > "$tmp/out"
printf '1. k\303\244y("\303\244") -> done("\303\244").\ndone("\303\244").\n' > "$tmp/expected"
diff -u "$tmp/expected" "$tmp/out"

# Reject a malformed UTF-8 submission, but continue to the next command.
if printf 'ready().\nbad("\377").\n:state\n' | "$pmri" > "$tmp/out" 2> "$tmp/err"; then
    echo 'pmri accepted malformed UTF-8' >&2
    exit 1
fi
printf 'ready().\n' > "$tmp/expected"
diff -u "$tmp/expected" "$tmp/out"
grep -F 'malformed UTF-8' "$tmp/err"

# Long input and final submission without LF must not be truncated.
awk 'BEGIN { printf "name(\""; for(i=0;i<10000;i++) printf "x"; printf "\").\n:state" }' |
    "$pmri" > "$tmp/out"
test "$(wc -c < "$tmp/out" | tr -d ' ')" -eq 10010
printf '%s\n' 'pmri batch tests passed'
