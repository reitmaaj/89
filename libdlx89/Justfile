set shell := ["sh", "-eu", "-c"]

CC := env_var_or_default("CC", "cc")
GREEN := env_var_or_default("GREEN", "../green/.agent/tmp/build/green")
E89 := env_var_or_default("E89", "..")

UNICODE89 := E89 + "/libunicode89"
UNICODE89LIB := UNICODE89 + "/build/libunicode89.a"

STRICT := "-std=c89 -pedantic-errors -Wall -Wextra -Werror -Wconversion -Wsign-conversion -Wstrict-prototypes -Wmissing-prototypes -Wold-style-definition -Wundef -Wshadow -Wformat=2 -Wno-long-long"

INC := "-Iinclude -Isrc"
DEPINC := "-I" + UNICODE89 + "/include"
TESTINC := INC + " -Itest/support"
TESTS := "test/support/dlx89_test.c"

default: build

# Build the sibling libunicode89 dependency.
deps:
	cd {{UNICODE89}} && just build

# Compile every library translation unit and archive libdlx89.a.
build: deps
	mkdir -p build
	rm -f build/*.o
	@for f in src/*.c; do \
	    name=$(basename "$f" .c); \
	    {{CC}} {{STRICT}} {{INC}} {{DEPINC}} -c "$f" -o "build/$name.o" || exit 1; \
	done
	@objs=""; \
	for f in build/*.o; do \
	    objs="$objs $f"; \
	done; \
	rm -f build/libdlx89.a; \
	ar rcs build/libdlx89.a $objs

# Compile-only gate: the public headers must compile standalone in strict C89
# under both GCC and Clang.
headers:
	mkdir -p build
	@for h in include/*.h include/dlx89/*.h; do \
	    [ -e "$h" ] || continue; \
	    printf 'headers: %s\n' "$h"; \
	    gcc {{STRICT}} {{INC}} {{DEPINC}} -x c -include "$h" -c /dev/null -o /dev/null || exit 1; \
	    clang {{STRICT}} {{INC}} {{DEPINC}} -x c -include "$h" -c /dev/null -o /dev/null || exit 1; \
	    gcc -std=c89 -pedantic -Wall -Wextra -Werror -Wno-long-long {{INC}} {{DEPINC}} -x c -include "$h" -c /dev/null -o /dev/null || exit 1; \
	    clang -std=c89 -pedantic -Wall -Wextra -Werror -Wno-long-long {{INC}} {{DEPINC}} -x c -include "$h" -c /dev/null -o /dev/null || exit 1; \
	done

# Smoke test first: one end-to-end path through the library.
smoke: build
	{{CC}} {{STRICT}} {{TESTINC}} {{DEPINC}} -o build/smoke test/smoke.c \
	    {{TESTS}} build/libdlx89.a {{UNICODE89LIB}}
	./build/smoke

# Unit tests, one small program per concern.
unit: build
	@ls test/unit/test_*.c >/dev/null 2>&1 || { echo "unit: no tests" >&2; exit 1; }
	@for t in test/unit/test_*.c; do \
	    [ -e "$t" ] || continue; \
	    name=$(basename "$t" .c); \
	    {{CC}} {{STRICT}} -Wno-unused-function {{TESTINC}} {{DEPINC}} \
	        -o "build/$name" "$t" {{TESTS}} build/libdlx89.a {{UNICODE89LIB}} || exit 1; \
	    ./build/"$name" || exit 1; \
	done

# Build the fault library: every source except the default memory seam, plus
# the failure-injecting seam. fault_mem.c also defines dlx89_alloc_init.
faultlib:
	mkdir -p build/fault
	rm -f build/fault/*.o build/fault/libdlx89-fault.a
	@for f in src/*.c; do \
	    if [ "$(basename "$f")" = "dlx89_priv_mem.c" ]; then continue; fi; \
	    name=$(basename "$f" .c); \
	    {{CC}} {{STRICT}} {{INC}} {{DEPINC}} -c "$f" -o "build/fault/$name.o" || exit 1; \
	done
	{{CC}} {{STRICT}} {{INC}} {{DEPINC}} -Itest/support -c test/fixtures/fault_mem.c -o build/fault/fault_mem.o
	ar rcs build/fault/libdlx89-fault.a build/fault/*.o

# Fail every allocation point of every allocation, requiring DLX89_ENOMEM and
# no leaked partial state.
fault: faultlib build
	{{CC}} {{STRICT}} -Wno-unused-function {{TESTINC}} {{DEPINC}} -o build/test_fault test/fault/test_fault.c {{TESTS}} build/fault/libdlx89-fault.a {{UNICODE89LIB}}
	./build/test_fault
	{{CC}} {{STRICT}} -Wno-unused-function {{TESTINC}} {{DEPINC}} -o build/test_fault_alloc test/fault/test_fault_alloc.c {{TESTS}} build/libdlx89.a {{UNICODE89LIB}}
	./build/test_fault_alloc

# Test-only CLI shared by the differential and conformance suites.
checkcli: build
	{{CC}} {{STRICT}} -Wno-unused-function {{INC}} {{DEPINC}} -o build/check test/differential/check.c build/libdlx89.a {{UNICODE89LIB}}

# Differential test against the independent Python reference parser.
differential: checkcli
	python3 test/differential/diff.py build/check 500

# Portable conformance corpus: valid, invalid, and canonical fixtures.
conformance: checkcli
	sh test/conformance/run.sh build/check test/conformance

# The 50 graded examples, each with a checked-in canonical companion.
examples: checkcli
	sh examples/run.sh build/check examples

# Deterministic random-byte and seed-mutation smoke.
fuzz: build
	{{CC}} {{STRICT}} -Wno-unused-function {{TESTINC}} {{DEPINC}} -o build/test_fuzz test/fuzz/fuzz_parse.c {{TESTS}} build/libdlx89.a {{UNICODE89LIB}}
	./build/test_fuzz

# Bounded exhaustive and mutation generation.
generated: build
	@for t in test/generated/test_*.c; do \
	    [ -e "$t" ] || continue; \
	    name=$(basename "$t" .c); \
	    {{CC}} {{STRICT}} -Wno-unused-function {{TESTINC}} {{DEPINC}} -o "build/$name" "$t" {{TESTS}} build/libdlx89.a {{UNICODE89LIB}} || exit 1; \
	    ./build/"$name" || exit 1; \
	done

# Bounded large-workload tests.
stress: build
	{{CC}} {{STRICT}} -Wno-unused-function {{TESTINC}} {{DEPINC}} -o build/test_stress test/stress/test_stress.c {{TESTS}} build/libdlx89.a {{UNICODE89LIB}}
	./build/test_stress

# Run every test.
test: smoke unit fault differential conformance generated stress fuzz examples

# Generate the compile databases and run the green profile gate.
green:
	sh scripts/gen_compile_db gcc build/gcc/compile_commands.json
	sh scripts/gen_compile_db clang build/clang/compile_commands.json
	{{GREEN}} check

# Full local gate: green profile, lint, every test, and the family audits.
check: green lint test api-convention error-convention

# Job split mirroring the test plan.
correctness: check
robustness: sanitize fault fuzz
deep: differential stress generated coverage coverage-selftest valgrind

# Release gate: check plus sanitizers, the strict C89 baseline, and the
# coverage, self-test, and valgrind gates.
release: check sanitize baseline coverage coverage-selftest valgrind examples

# Strict C89 portability baseline over all sources and headers.
baseline:
	make -f c89-baseline.mk check EXTRA="{{INC}} {{DEPINC}} -Itest/support"

# Rebuild the library and smoke under ASan + UBSan.
sanitize:
	sh scripts/sanitize.sh

# Require complete line and branch coverage over src/.
coverage:
	sh scripts/coverage.sh

# Prove the coverage gate rejects incomplete reports.
coverage-selftest:
	sh scripts/coverage-selftest.sh

# Run the fast suite under valgrind memcheck (skips when unavailable).
valgrind:
	sh scripts/valgrind.sh

# Optional libFuzzer target; skips when the clang fuzzer runtime is absent.
fuzz-libfuzzer: build
	@if printf 'int x;\n' | clang -fsanitize=fuzzer -x c -c - -o /dev/null 2>/dev/null; then \
	    clang -std=c89 -g -O1 -fsanitize=fuzzer,address,undefined \
	        -Wno-missing-prototypes {{INC}} {{DEPINC}} \
	        -o build/fuzz_target test/fuzz/fuzz_target.c \
	        build/libdlx89.a {{UNICODE89LIB}} || exit 1; \
	    ./build/fuzz_target -runs=20000 -max_len=256 || exit 1; \
	else \
	    echo "fuzz-libfuzzer: clang fuzzer runtime unavailable; skipped"; \
	fi

# Lint shell scripts and check C/header formatting.
lint:
	@for f in scripts/* test/conformance/*.sh examples/*.sh test/*.sh; do \
	    [ -e "$f" ] || continue; \
	    case "$f" in *.conf) continue ;; esac; \
	    shellcheck -s sh "$f" || exit 1; \
	    shellcheck -s bash "$f" || exit 1; \
	done
	@for f in src/*.c src/*.h include/*.h include/dlx89/*.h test/*.c test/support/*.c test/support/*.h test/unit/*.c test/fault/*.c test/fixtures/*.c test/differential/*.c test/generated/*.c test/stress/*.c test/fuzz/*.c; do \
	    [ -e "$f" ] || continue; \
	    clang-format --dry-run --Werror "$f" || { echo "needs formatting: $f"; exit 1; }; \
	done

# Rewrite sources to canonical formatting.
format:
	@for f in src/*.c src/*.h include/*.h include/dlx89/*.h test/*.c test/support/*.c test/support/*.h test/unit/*.c test/fault/*.c test/fixtures/*.c test/differential/*.c test/generated/*.c test/stress/*.c test/fuzz/*.c; do \
	    [ -e "$f" ] || continue; \
	    clang-format -i "$f"; \
	done

# Family API convention check: source rules plus this archive's
# exported-symbol classification.
api-convention: build
	sh scripts/check-api-convention.sh --symbols --lib .

# CONVENTIONS.md section 14 error-surface check.
error-convention:
	sh scripts/check-error-convention.sh --lib .

# Verify required external tools are available.
doctor:
	@command -v gcc >/dev/null 2>&1 || { echo "missing: gcc"; exit 1; }
	@command -v clang >/dev/null 2>&1 || { echo "missing: clang"; exit 1; }
	@command -v clang-tidy >/dev/null 2>&1 || { echo "missing: clang-tidy"; exit 1; }
	@command -v clang-format >/dev/null 2>&1 || { echo "missing: clang-format"; exit 1; }
	@command -v shellcheck >/dev/null 2>&1 || { echo "missing: shellcheck"; exit 1; }
	@command -v just >/dev/null 2>&1 || { echo "missing: just"; exit 1; }
	@command -v ar >/dev/null 2>&1 || { echo "missing: ar"; exit 1; }
	@echo "doctor: all prerequisites present"

clean:
	rm -rf build build-san
