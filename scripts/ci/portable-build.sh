#!/bin/sh
set -eu

# Run from the repository root; the selected make and shell must be absolute.
make_tool=$1
recipe_shell=$2
cd libmcmc89
"$make_tool" SHELL="$recipe_shell" clean
"$make_tool" SHELL="$recipe_shell" check
"$make_tool" SHELL="$recipe_shell" -q build/libmcmc89.a
# A header timestamp change must invalidate the archive.
sleep 1
touch include/mcmc89.h
status=0
"$make_tool" SHELL="$recipe_shell" -q build/libmcmc89.a || status=$?
test "$status" -eq 1
"$make_tool" SHELL="$recipe_shell" check
"$make_tool" SHELL="$recipe_shell" -q build/libmcmc89.a
"$make_tool" SHELL="$recipe_shell" clean
test ! -d build
