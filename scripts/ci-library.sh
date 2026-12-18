#!/usr/bin/env bash
set -euo pipefail

lib="${1:?usage: ci-library.sh libname [profile]}"
profile="${2:-test}"
case "$lib" in
  lib*89|lib*89-core|llm89) ;;
  *) echo "Invalid library name: $lib" >&2; exit 2 ;;
esac
test -d "$lib" || { echo "Missing library directory $lib" >&2; exit 2; }
cd "$lib"

run_make() {
  local cc="$1" std="$2" extra="${3:-}"
  make clean
  make CC="$cc" CSTD="$std" CFLAGS="-O1 -g -Wall -Wextra -Werror -pedantic-errors $extra" check
}

case "$profile" in
  test)
    : "${CC:=gcc}"
    : "${CSTD:=c89}"
    run_make "$CC" "$CSTD"
    ;;
  sanitize)
    run_make clang c23 "-fno-omit-frame-pointer -fsanitize=address,undefined"
    ;;
  static)
    command -v clang-tidy
    if test -f compile_commands.json; then
      find src -type f -name '*.c' -print0 | xargs -0 -r clang-tidy -p .
    elif command -v scan-build >/dev/null 2>&1; then
      scan-build --status-bugs make clean check
    else
      echo "No compilation database/scan-build: static analysis cannot run" >&2
      exit 1
    fi
    ;;
  cxx)
    make clean
    make CC=gcc CXX=g++ CSTD=c89 CXXSTD=c++98 check
    make clean
    make CC=clang CXX=clang++ CSTD=c23 CXXSTD=c++23 check
    ;;
  *)
    echo "Unknown CI profile $profile" >&2; exit 2 ;;
esac
