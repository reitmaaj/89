#!/bin/sh -eu
# string89-portability-audit.sh - tripwire for nonportable pointer logic.
#
# Production code must not order or subtract pointers that may belong to
# unrelated objects, and must not bridge pointer comparison through
# integers. The removed overlap-classification machinery must stay gone.
# The curated shapes below encode that machinery and its common
# re-introductions: uintptr casts, the overlap helper name, alias-offset
# helpers, relational comparisons against a base pointer or a source/data
# pointer, and pointer subtraction.

ROOT=$(CDPATH='' cd -- "$(dirname -- "$0")/.." && pwd)
PATTERN='uintptr_t|intptr_t|string89_priv_overlaps|overlaps|alias_offset|shift_ptr|src *- *base|< *base|> *base|<= *base|>= *base|src *[<>]=? |data *[<>]=? '

if grep -REn -- "$PATTERN" "$ROOT/src" "$ROOT/include"; then
    echo "string89-portability-audit: nonportable pointer logic found" >&2
    exit 1
fi
echo "string89-portability-audit: clean"
