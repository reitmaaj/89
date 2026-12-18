#!/usr/bin/env bash
# Run independent static gates on the captured native compiler commands.
set -euo pipefail
lib=$1 analyzer=$2
root=$(cd "$(dirname "$0")/../.." && pwd)
db="$root/.ci-results/$lib/compile_commands.json"
test -s "$db"
case "$analyzer" in
  tidy)
    clang-tidy-19 --version
    clang-tidy-19 --checks='*' --list-checks
    clang-tidy-19 --config-file="$root/.clang-tidy" --verify-config
    run-clang-tidy-19 -clang-tidy-binary clang-tidy-19 -p "$(dirname "$db")" -j 2
    ;;
  cppcheck)
    cppcheck --version
    cppcheck --project="$db" --enable=all --inconclusive --error-exitcode=1
    ;;
  ctu)
    CodeChecker version
    CodeChecker checkers --analyzers clangsa
    CodeChecker analyze "$db" --output "$root/.ci-results/$lib/ctu" --analyzers clangsa --ctu --enable-all --jobs 2
    CodeChecker parse "$root/.ci-results/$lib/ctu"
    ;;
  *) exit 2 ;;
esac
