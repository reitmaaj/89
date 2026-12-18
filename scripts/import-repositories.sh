#!/usr/bin/env bash
# Import pinned public source trees as ordinary directories. No private checkout.
set -euo pipefail
cd "$(git rev-parse --show-toplevel)"
test -z "$(git status --porcelain)" || { echo "Clean checkout required" >&2; exit 1; }
while read -r lib sha tree; do
    case "$lib" in
      libcat89|libdatalog89|libdldb89|libdlq89|libdlx89|libjson89|libmcmc89|libpmr89|libstring89|libunicode89) ;;
      *) echo "Unexpected library: $lib" >&2; exit 1;;
    esac
    test ! -e "$lib"
    # Anonymous public API and Git access only, never a private source token.
    curl --fail --silent --show-error "https://api.github.com/repos/reitmaaj/$lib" |
      python3 -c 'import json,sys; r=json.load(sys.stdin); assert r["visibility"]=="public" and r["full_name"]=="reitmaaj/"+sys.argv[1]' "$lib"
    git -c http.https://github.com/.extraheader= fetch --no-tags --depth=1 "https://github.com/reitmaaj/$lib.git" "$sha"
    test "$(git rev-parse FETCH_HEAD)" = "$sha"
    test "$(git rev-parse FETCH_HEAD^{tree})" = "$tree"
    if git ls-tree -r FETCH_HEAD | grep -q '^160000 '; then
        echo "Source contains a submodule: $lib" >&2; exit 1
    fi
    git read-tree --prefix="$lib/" -u FETCH_HEAD
    test "$(git rev-parse "$(git write-tree):$lib")" = "$tree"
    printf 'Verified %s %s\n' "$lib" "$tree"
done < imports.tsv
git diff --cached --stat
