set shell := ["sh", "-eu", "-c"]

CC := env_var_or_default("CC", "cc")
GREEN := env_var_or_default("GREEN", "../green/.agent/tmp/build/green")
UNICODE89 := env_var_or_default("UNICODE89", "../libunicode89")
UNICODE89INC := UNICODE89 + "/include"
UNICODE89LIB := UNICODE89 + "/build/libunicode89.a"
UNICODE89LIB32 := UNICODE89 + "/build/32/libunicode89.a"

STRICT := "-std=c89 -pedantic-errors -Wall -Wextra -Werror -Wconversion -Wsign-conversion -Wstrict-prototypes -Wmissing-prototypes -Wold-style-definition -Wundef -Wshadow -Wformat=2 -Wno-long-long"
TESTFLAGS := "-Wno-unused-function"
TESTINC := "-Iinclude -I" + UNICODE89INC + " -Isrc -Itest/support"

SRC := "src/string89_alloc.c src/string89_view.c src/string89_string.c src/string89_buf.c src/string89_status.c"
LIB := "build/libstring89.a"
LIB32 := "build/32/libstring89.a"

default: build

# Build the sibling libunicode89 dependency (Unicode facts).
deps:
	cd {{UNICODE89}} && just build

# Compile every library translation unit and archive libstring89.a.
build: deps
	mkdir -p build
	@for f in {{SRC}}; do \
	    name=$(basename "$f" .c); \
	    {{CC}} {{STRICT}} -Iinclude -I{{UNICODE89INC}} -c "$f" -o "build/$name.o" || exit 1; \
	done
	@objs=""; \
	for f in build/*.o; do \
	    objs="$objs $f"; \
	done; \
	rm -f {{LIB}}; \
	ar rcs {{LIB}} $objs

# Build the sibling libunicode89 dependency for ILP32.
deps32:
	cd {{UNICODE89}} && just build32

# Best-effort 32-bit library build; reports a skip when multilib is absent.
build32: deps32
	@mkdir -p build/32; \
	if ! printf '#include <stdio.h>\nint main(void){return 0;}\n' | {{CC}} -m32 -x c - -o build/32/probe 2>/dev/null; then \
	    echo "build32: SKIPPED: no 32-bit toolchain (install gcc multilib)"; \
	    exit 0; \
	fi; \
	for f in {{SRC}}; do \
	    name=$(basename "$f" .c); \
	    {{CC}} {{STRICT}} -m32 -Iinclude -I{{UNICODE89INC}} -c "$f" -o "build/32/$name.o" || exit 1; \
	done; \
	objs=""; \
	for f in build/32/*.o; do \
	    objs="$objs $f"; \
	done; \
	rm -f {{LIB32}}; \
	ar rcs {{LIB32}} $objs; \
	echo "build32: ok"

# Run the whole fast suite on ILP32 when the toolchain supports it.
test32: build32
	@if [ ! -f {{LIB32}} ]; then exit 0; fi; \
	{{CC}} {{STRICT}} {{TESTFLAGS}} {{TESTINC}} -m32 \
	    -o build/32/smoke test/smoke.c test/support/string89_test.c {{LIB32}} {{UNICODE89LIB32}} || exit 1; \
	./build/32/smoke || exit 1; \
	for t in test/unit/test_*.c test/fault/test_*.c test/model/test_*.c test/corpus/test_*.c; do \
	    [ -e "$t" ] || continue; \
	    name=$(basename "$t" .c); \
	    {{CC}} {{STRICT}} {{TESTFLAGS}} {{TESTINC}} -m32 \
	        -o "build/32/$name" "$t" test/support/string89_test.c {{LIB32}} {{UNICODE89LIB32}} || exit 1; \
	    ./build/32/$name || exit 1; \
	done

# Smoke test first: one end-to-end path through the library.
smoke: build
	{{CC}} {{STRICT}} {{TESTFLAGS}} {{TESTINC}} \
	    -o build/smoke test/smoke.c test/support/string89_test.c {{LIB}} {{UNICODE89LIB}}
	./build/smoke

# Unit tests, one small program per concern.
unit: build
	@for t in test/unit/test_*.c; do \
	    [ -e "$t" ] || continue; \
	    name=$(basename "$t" .c); \
	    {{CC}} {{STRICT}} {{TESTFLAGS}} {{TESTINC}} \
	        -o "build/$name" "$t" test/support/string89_test.c {{LIB}} {{UNICODE89LIB}} || exit 1; \
	    ./build/$name || exit 1; \
	done

# Fault-injection and checked-arithmetic tests.
fault: build
	@for t in test/fault/test_*.c; do \
	    [ -e "$t" ] || continue; \
	    name=$(basename "$t" .c); \
	    {{CC}} {{STRICT}} {{TESTFLAGS}} {{TESTINC}} \
	        -o "build/$name" "$t" test/support/string89_test.c {{LIB}} {{UNICODE89LIB}} || exit 1; \
	    ./build/$name || exit 1; \
	done

# Deterministic reference-model tests.
model: build
	@for t in test/model/test_*.c; do \
	    [ -e "$t" ] || continue; \
	    name=$(basename "$t" .c); \
	    {{CC}} {{STRICT}} {{TESTFLAGS}} {{TESTINC}} \
	        -o "build/$name" "$t" test/support/string89_test.c {{LIB}} {{UNICODE89LIB}} || exit 1; \
	    ./build/$name || exit 1; \
	done

# UTF-8 validity corpus differential against libunicode89.
corpus: build
	@for t in test/corpus/test_*.c; do \
	    [ -e "$t" ] || continue; \
	    name=$(basename "$t" .c); \
	    {{CC}} {{STRICT}} {{TESTFLAGS}} {{TESTINC}} \
	        -o "build/$name" "$t" test/support/string89_test.c {{LIB}} {{UNICODE89LIB}} || exit 1; \
	    ./build/$name || exit 1; \
	done

# Guard-page tests (POSIX mmap; excluded from the green source gate).
guard: build
	{{CC}} -std=c99 -pedantic-errors -Wall -Wextra -Werror {{TESTINC}} \
	    -o build/guard test/guard/test_guard_pages.c test/support/string89_test.c \
	    {{LIB}} {{UNICODE89LIB}}
	./build/guard

# C++23 header compile checks (g++ and clang++). Outputs live in build/cpp so
# they never re-enter the library archive built from build/*.o.
cpp-check:
	mkdir -p build/cpp
	g++ -std=c++23 -pedantic-errors -Wall -Wextra -Werror -Iinclude -I{{UNICODE89INC}} \
	    -c test/cpp/header_check.cpp -o build/cpp/header_check_gpp.o
	clang++ -std=c++23 -pedantic-errors -Wall -Wextra -Werror -Iinclude -I{{UNICODE89INC}} \
	    -c test/cpp/header_check.cpp -o build/cpp/header_check_clangpp.o

# Run every fast suite (smoke first, then the rest).
test: smoke unit fault model corpus

# Behavioral matrix: gcc/clang x C89/C23, run every unit, fault, and model test.
matrix:
	sh scripts/matrix.sh

# ASan + UBSan build of the library and the full fast suite.
sanitize:
	sh scripts/sanitize.sh

# Valgrind memcheck over the smoke, unit, fault, and model tests.
valgrind:
	sh scripts/valgrind.sh

# Portability tripwire: no nonportable pointer logic in production code.
portability:
	sh scripts/string89-portability-audit.sh

# Extended deterministic model stress (CI/nightly; env-var driven seeds).
stress: build
	@for t in test/model/test_*.c; do \
	    [ -e "$t" ] || continue; \
	    name=$(basename "$t" .c); \
	    {{CC}} {{STRICT}} {{TESTFLAGS}} {{TESTINC}} \
	        -o "build/$name" "$t" test/support/string89_test.c {{LIB}} {{UNICODE89LIB}} || exit 1; \
	    STRING89_MODEL_SEEDS=100000 "./build/$name" || exit 1; \
	done

# Developer CI gate: everything fast.
ci: lint build test guard cpp-check check portability api-convention error-convention

# Full CI gate: adds the compiler matrix, sanitizers, valgrind, ILP32, stress.
ci-full: ci matrix sanitize valgrind
	just build32
	just test32
	just stress

# Generate the GCC and Clang compilation databases, then run the seven-cell
# green matrix from this project root.
green:
	sh scripts/gen_compile_db gcc build/gcc/compile_commands.json
	sh scripts/gen_compile_db clang build/clang/compile_commands.json
	{{GREEN}} check

# green-compliance gate plus the no-Unicode-codec, API-coverage, and
# portability audits.
check: green
	sh scripts/string89-audit.sh
	sh scripts/api-coverage.sh
	sh scripts/string89-portability-audit.sh

# Lint shell scripts and check C/header formatting.
lint:
	@for f in scripts/*; do \
	    [ -e "$f" ] || continue; \
	    case "$f" in *.conf) continue ;; esac; \
	    shellcheck -s sh "$f" || exit 1; \
	    shellcheck -s bash "$f" || exit 1; \
	done
	@for f in src/*.c src/*.h include/*.h test/*.c test/support/*.c test/support/*.h test/unit/*.c test/fault/*.c test/model/*.c test/corpus/*.c test/guard/*.c; do \
	    [ -e "$f" ] || continue; \
	    clang-format --dry-run --Werror "$f" || { echo "needs formatting: $f"; exit 1; }; \
	done
	sh scripts/string89-audit.sh
	sh scripts/api-coverage.sh

# Rewrite sources to canonical formatting.
format:
	@for f in src/*.c src/*.h include/*.h test/*.c test/support/*.c test/support/*.h test/unit/*.c test/fault/*.c test/model/*.c test/corpus/*.c test/guard/*.c; do \
	    [ -e "$f" ] || continue; \
	    clang-format -i "$f"; \
	done

clean:
	rm -rf build

# Family API convention check: source rules plus this archive's
# exported-symbol classification.
api-convention: build
	sh scripts/check-api-convention.sh --symbols --lib .

# CONVENTIONS.md section 14 error-surface check.
error-convention:
	sh scripts/check-error-convention.sh --lib .
