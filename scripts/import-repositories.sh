#!/usr/bin/env bash
# Imports all matching owner repositories as ordinary directories; no submodules.
# Requires git, gh, rsync, python3; authentication with read access to private repos.
set -euo pipefail
test -d .git || { echo "Run from monorepo root" >&2; exit 2; }
test -f CONVENTIONS.md || { echo "Run on migration branch" >&2; exit 2; }
root="$(pwd)"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
mapfile -t libs < <(gh repo list reitmaaj --limit 1000 --json name --jq '.[].name' | grep -E '^(lib.*89(-core)?|llm89)$' | sort)
for lib in "${libs[@]}"; do
  echo "Importing $lib"
  gh repo clone "reitmaaj/$lib" "$tmp/$lib" -- --depth 1
  mkdir -p "$root/$lib"
  rsync -a --exclude .git --exclude build --exclude msvc-build "$tmp/$lib/" "$root/$lib/"
  git add -- "$lib"
done
printf 'Imported %s library trees\n' "${#libs[@]}"
git status --short
echo 'Review licences, embedded secrets, private-source exposure, CI and tree inventory before publishing.'
