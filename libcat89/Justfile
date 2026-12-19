CC := env_var_or_default("CC", "cc")
CXX := env_var_or_default("CXX", "c++")
BOOST_CXXFLAGS := env_var_or_default("BOOST_CXXFLAGS", "")
CXXSTRICT := "-std=c++17 -pedantic-errors -Wall -Wextra -Werror"
OPENSPIEL_CXXFLAGS := env_var_or_default("OPENSPIEL_CXXFLAGS", "")
OPENSPIEL_LIBS := env_var_or_default("OPENSPIEL_LIBS", "-lopen_spiel")
Z3_CFLAGS := env_var_or_default("Z3_CFLAGS", "")
Z3_LIBS := env_var_or_default("Z3_LIBS", "-lz3")
HIGHS_CFLAGS := env_var_or_default("HIGHS_CFLAGS", "-isystem /usr/include/highs -Wno-error=unused-function")
HIGHS_LIBS := env_var_or_default("HIGHS_LIBS", "-lhighs")
GREEN := env_var_or_default("GREEN", "../green/.agent/tmp/build/green")
STRICT := "-std=c89 -pedantic-errors -Wall -Wextra -Werror -Wconversion -Wsign-conversion -Wstrict-prototypes -Wmissing-prototypes -Wold-style-definition -Wundef -Wshadow -Wformat=2 -Wno-long-long"

# Public headers and sources. libcat89 is self-contained (no sibling deps).
# Every translation unit under src/ is compiled into the archive.

# Compile every library translation unit and archive build/libcat89.a.
build:
	mkdir -p build
	@sources=$(sh scripts/source-files standard) || exit 1; \
	for f in $sources; do \
	    name=$(basename "$f" .c); \
	    {{CC}} {{STRICT}} -Iinclude -Isrc -c "$f" -o "build/$name.o" || exit 1; \
	done
	rm -f build/libcat89.a
	@sources=$(sh scripts/source-files standard) || exit 1; \
	objs=""; for f in $sources; do \
	    name=$(basename "$f" .c); \
	    objs="$objs build/$name.o"; \
	done; \
	ar rcs build/libcat89.a $objs

# Compile every library translation unit with the test hooks enabled and
# archive build/libcat89-test.a. Tests link this archive; the production
# archive never carries test hooks.
build-test: build
	mkdir -p build/test
	rm -f build/test/*.o
	@sources=$(sh scripts/source-files standard) || exit 1; \
	for f in $sources; do \
	    name=$(basename "$f" .c); \
	    {{CC}} {{STRICT}} -DCAT89_TESTING -Iinclude -Isrc -c "$f" -o "build/test/$name.o" || exit 1; \
	done
	rm -f build/libcat89-test.a
	ar rcs build/libcat89-test.a build/test/*.o

# Compile shared test fixtures into a small archive (mock/finite categories).
fixtures: build
	mkdir -p build
	@for f in test/fixtures/*.c; do \
	    [ -e "$f" ] || continue; \
	    name=fix_$(basename "$f" .c); \
	    {{CC}} {{STRICT}} -Wno-unused-function -Iinclude -Isrc -Itest/fixtures -c "$f" -o "build/$name.o" || exit 1; \
	done
	rm -f build/libcat89-fixtures.a
	ar rcs build/libcat89-fixtures.a build/fix_*.o

# Compile-only gate: each public header must compile standalone in strict C89.
headers: build
	@for h in include/cat89.h include/cat89/*.h; do \
	    printf 'headers: %s\n' "$h"; \
	    {{CC}} {{STRICT}} -Iinclude -x c -include "$h" -c /dev/null -o /dev/null; \
	done

# Smoke test first: one end-to-end path through the library.
smoke: fixtures build-test
	{{CC}} {{STRICT}} -Wno-unused-function -Iinclude -Itest -Itest/fixtures -o build/smoke \
	    test/smoke.c build/libcat89-fixtures.a build/libcat89-test.a
	./build/smoke

# Unit tests, one small program per concern.
unit: fixtures build-test
	@for t in test/unit/test_*.c; do \
	    [ -e "$t" ] || continue; \
	    name=$(basename "$t" .c); \
	    {{CC}} {{STRICT}} -Wno-unused-function -Iinclude -Isrc -Itest -Itest/unit -Itest/fixtures \
	        -o "build/$name" "$t" build/libcat89-fixtures.a build/libcat89-test.a || exit 1; \
	    ./build/$name || exit 1; \
	done

# Run every test (smoke runs first, then the unit suite).
test: smoke unit extension-layout

# Generate the GCC and Clang compilation databases, then run the green matrix.
green:
	sh scripts/gen_compile_db gcc build/gcc/compile_commands.json
	sh scripts/gen_compile_db clang build/clang/compile_commands.json
	{{GREEN}} check

# Green-compliance gate (the seven-cell matrix).
check: green

# Strict C89 portability baseline over all sources and headers.
baseline:
	make -f c89-baseline.mk check EXTRA="-Iinclude -Isrc -Itest -Itest/unit -Itest/fixtures"

# Lint shell scripts and check C/header formatting.
lint:
	@for f in scripts/*.sh test/*.sh; do \
	    [ -e "$f" ] || continue; \
	    shellcheck -s sh "$f" || exit 1; \
	    shellcheck -s bash "$f" || exit 1; \
	done
	@sources=$(sh scripts/source-files standard) || exit 1; \
	for f in $sources src/*.h extensions/*/src/*.h include/cat89.h include/cat89/*.h test/*.c test/unit/*.c test/fixtures/*.c test/*.h; do \
	    [ -e "$f" ] || continue; \
	    clang-format --dry-run --Werror "$f" || { echo "needs formatting: $f"; exit 1; }; \
	done
	sh scripts/check_arch.sh

# ABI / architecture hygiene gates (core isolation, header-DAG, symbol surface).
arch: build
	sh scripts/check_arch.sh

# Rewrite sources to canonical formatting.
format:
	@sources=$(sh scripts/source-files standard) || exit 1; \
	for f in $sources src/*.h extensions/*/src/*.h include/cat89.h include/cat89/*.h test/*.c test/unit/*.c test/fixtures/*.c test/*.h; do \
	    [ -e "$f" ] || continue; \
	    clang-format -i "$f"; \
	done

# Verify required external tools are available.
doctor:
	@command -v gcc >/dev/null 2>&1 || { echo "missing: gcc"; exit 1; }
	@command -v clang >/dev/null 2>&1 || { echo "missing: clang"; exit 1; }
	@command -v clang-tidy >/dev/null 2>&1 || { echo "missing: clang-tidy"; exit 1; }
	@command -v clang-format >/dev/null 2>&1 || { echo "missing: clang-format"; exit 1; }
	@command -v just >/dev/null 2>&1 || { echo "missing: just"; exit 1; }
	@echo "doctor: all prerequisites present"

# Build and run the whole suite under ASan + UBSan + LSan (fail on any issue).
sanitize:
	mkdir -p build-san
	@sources=$(sh scripts/source-files standard) || exit 1; \
	for f in $sources; do \
	    name=$(basename "$f" .c); \
	    {{CC}} {{STRICT}} -DCAT89_TESTING -fsanitize=address,undefined -fno-omit-frame-pointer -g -Iinclude -Isrc -c "$f" -o "build-san/$name.o" || exit 1; \
	done
	rm -f build-san/libcat89.a
	@sources=$(sh scripts/source-files standard) || exit 1; \
	objs=""; for f in $sources; do \
	    name=$(basename "$f" .c); \
	    objs="$objs build-san/$name.o"; \
	done; \
	ar rcs build-san/libcat89.a $objs
	@for f in test/fixtures/*.c; do \
	    [ -e "$f" ] || continue; \
	    name=fix_$(basename "$f" .c); \
	    {{CC}} {{STRICT}} -Wno-unused-function -fsanitize=address,undefined -fno-omit-frame-pointer -g -Iinclude -Isrc -Itest/fixtures -c "$f" -o "build-san/$name.o" || exit 1; \
	done
	rm -f build-san/libcat89-fixtures.a
	ar rcs build-san/libcat89-fixtures.a build-san/fix_*.o
	@for t in test/unit/test_*.c; do \
	    [ -e "$t" ] || continue; \
	    name=$(basename "$t" .c); \
	    {{CC}} {{STRICT}} -Wno-unused-function -fsanitize=address,undefined -fno-omit-frame-pointer -g -Iinclude -Isrc -Itest -Itest/unit -Itest/fixtures \
	        -o "build-san/$name" "$t" build-san/libcat89-fixtures.a build-san/libcat89.a || exit 1; \
	    ASAN_OPTIONS=detect_leaks=1 ./build-san/$name || exit 1; \
	done
	@{{CC}} {{STRICT}} -Wno-unused-function -fsanitize=address,undefined -fno-omit-frame-pointer -g -Iinclude -Isrc -Itest -Itest/fixtures \
	    -o build-san/smoke test/smoke.c build-san/libcat89-fixtures.a build-san/libcat89.a
	ASAN_OPTIONS=detect_leaks=1 ./build-san/smoke

# Clean both build trees.
clean:
	rm -rf build build-san

# Family API convention check: source rules plus this archive's
# exported-symbol classification.
api-convention: build
	sh scripts/check-api-convention.sh --symbols --lib .

# CONVENTIONS.md section 14 error-surface check.
error-convention:
	sh scripts/check-error-convention.sh --lib .

# End-to-end transport inference benchmark, separate optimized archive.
bench-build:
	mkdir -p build/bench
	@sources=$(sh scripts/source-files standard) || exit 1; \
	for f in $sources; do \
	    name=$(basename "$f" .c); \
	    {{CC}} {{STRICT}} -O2 -Iinclude -Isrc -c "$f" -o "build/bench/$name.o" || exit 1; \
	done
	rm -f build/bench/libcat89.a
	@sources=$(sh scripts/source-files standard) || exit 1; \
	objs=""; for f in $sources; do \
	    name=$(basename "$f" .c); \
	    objs="$objs build/bench/$name.o"; \
	done; ar rcs build/bench/libcat89.a $objs
	{{CC}} {{STRICT}} -O2 -Iinclude bench/transport/*.c build/bench/libcat89.a -o build/bench/transport

bench-check: bench-build
	@row=$(./build/bench/transport verify small 12 7) && \
	    printf '%s\n' "$row" && \
	    test "$(printf '%s\n' "$row" | cut -d, -f15)" = "54b6a8aa"
	@row=$(./build/bench/transport verify-indexed small 12 7) && \
	    printf '%s\n' "$row" && \
	    test "$(printf '%s\n' "$row" | cut -d, -f15)" = "54b6a8aa"
	@row=$(./build/bench/transport verify-family small 12 7) && \
	    printf '%s\n' "$row" && \
	    test "$(printf '%s\n' "$row" | cut -d, -f15)" = "54b6a8aa"

bench size="small" repeats="5" epochs="100" seed="7": bench-build
	LC_ALL=C sh bench/transport/run.sh ./build/bench/transport "{{size}}" "{{repeats}}" "{{epochs}}" "{{seed}}"

# Compare indexed implementations without the slow synchronous solver.
bench-family size="small" repeats="5" epochs="100" seed="7": bench-build
	LC_ALL=C sh bench/transport/run.sh ./build/bench/transport "{{size}}" "{{repeats}}" "{{epochs}}" "{{seed}}" fast

# Independent category core; does not compile any derived structure/backend.
build-core:
	mkdir -p build/core
	rm -f build/core/*.o build/core/libcat89.a
	@for f in $(sh scripts/source-files core); do \
	    name=$(basename "$f" .c); \
	    {{CC}} {{STRICT}} -Iinclude -Isrc -c "$f" -o "build/core/$name.o" || exit 1; \
	done
	ar rcs build/core/libcat89.a build/core/*.o

test-core: build-core
	{{CC}} {{STRICT}} -Iinclude -Itest -o build/core/test_extension test/unit/test_extension.c build/core/libcat89.a
	./build/core/test_extension

# Foundation and selected profiles have independent output directories.
build-foundation:
	just build-profile foundation

build-selected extensions:
	just build-profile selected {{quote(extensions)}}

build-full:
	just build-profile full

build-profile profile extensions="":
	@case {{quote(profile)}} in foundation|selected|full) : ;; *) exit 1 ;; esac
	mkdir -p build/{{profile}}
	rm -f build/{{profile}}/*.o build/{{profile}}/libcat89.a
	@if [ {{quote(profile)}} = selected ]; then \
	    sources=$(sh scripts/source-files selected {{quote(extensions)}}) || exit 1; \
	else \
	    sources=$(sh scripts/source-files {{quote(profile)}}) || exit 1; \
	fi; \
	for f in $sources; do \
	    name=$(basename "$f"); name=${name%.*}; \
	    case "$f" in extensions/solver_z3/*) extra="{{Z3_CFLAGS}}" ;; extensions/solver_highs/*) extra="{{HIGHS_CFLAGS}}" ;; *) extra="" ;; esac; \
	    case "$f" in \
	        extensions/graph_boost/*.cpp) {{CXX}} {{CXXSTRICT}} {{BOOST_CXXFLAGS}} -Iinclude -c "$f" -o "build/{{profile}}/$name.o" || exit 1 ;; \
	        *.cpp) {{CXX}} -std=c++20 -Wall -Wextra {{OPENSPIEL_CXXFLAGS}} -Iinclude -c "$f" -o "build/{{profile}}/$name.o" || exit 1 ;; \
	        *) {{CC}} {{STRICT}} $extra -Iinclude -Isrc -c "$f" -o "build/{{profile}}/$name.o" || exit 1 ;; \
	    esac; \
	done
	ar rcs build/{{profile}}/libcat89.a build/{{profile}}/*.o

# Link every translation unit, not just archive members pulled by the test.
# This detects accidental unresolved dependencies on omitted extensions.
test-foundation: build-foundation
	{{CC}} {{STRICT}} -Iinclude -Itest -o build/foundation/test_extension test/unit/test_extension.c build/foundation/*.o
	./build/foundation/test_extension

test-selected extensions:
	just build-selected {{quote(extensions)}}
	@libs=""; if [ -f build/selected/cat89_solver_z3.o ]; then libs="{{Z3_LIBS}}"; fi; \
	if [ -f build/selected/cat89_solver_highs.o ]; then libs="$libs {{HIGHS_LIBS}}"; fi; \
	if [ -f build/selected/cat89_game_search_openspiel.o ]; then libs="$libs {{OPENSPIEL_LIBS}}"; fi; \
	if [ -f build/selected/cat89_game_search_openspiel.o ] || [ -f build/selected/cat89_graph_boost.o ]; then \
	    {{CC}} {{STRICT}} -Iinclude -Itest -c test/unit/test_extension.c -o build/selected/test_extension.tmp || exit 1; \
	    {{CXX}} -o build/selected/test_extension build/selected/test_extension.tmp build/selected/*.o $libs || exit 1; \
	else \
	    {{CC}} {{STRICT}} -Iinclude -Itest -o build/selected/test_extension test/unit/test_extension.c build/selected/*.o $libs; \
	fi
	./build/selected/test_extension

extension-layout:
	sh scripts/test-extension-layout.sh

# Differential native/Z3 tests; the default suite needs no Z3 installation.
test-z3:
	just build-selected "finset_query acset_query solver_native solver_z3"
	{{CC}} {{STRICT}} -DCAT89_TEST_Z3 -Iinclude -Itest -o build/selected/test_constraint test/unit/test_constraint.c build/selected/libcat89.a {{Z3_LIBS}}
	./build/selected/test_constraint
	{{CC}} {{STRICT}} -DCAT89_TEST_Z3 -Iinclude -Itest -o build/selected/test_finset_query test/unit/test_finset_query.c build/selected/libcat89.a {{Z3_LIBS}}
	./build/selected/test_finset_query
	{{CC}} {{STRICT}} -DCAT89_TEST_Z3 -Iinclude -Itest -o build/selected/test_acset test/unit/test_acset.c build/selected/libcat89.a {{Z3_LIBS}}
	./build/selected/test_acset

verify-extension:
	sh scripts/verify-extension.sh

# Optional LP/MILP differential tests (independent of Z3).
test-highs:
	just build-selected "polyrel networkopt rewrite_opt lexopt solver_highs"
	{{CC}} {{STRICT}} -DCAT89_TEST_HIGHS -Iinclude -Itest -o build/selected/test_optimization test/unit/test_optimization.c build/selected/libcat89.a {{HIGHS_LIBS}}
	./build/selected/test_optimization
	{{CC}} {{STRICT}} -DCAT89_TEST_HIGHS -Iinclude -Itest -o build/selected/test_networkopt test/unit/test_networkopt.c build/selected/libcat89.a {{HIGHS_LIBS}}
	./build/selected/test_networkopt
	{{CC}} {{STRICT}} -DCAT89_TEST_HIGHS -Iinclude -Itest -o build/selected/test_polyrel test/unit/test_polyrel.c build/selected/libcat89.a {{HIGHS_LIBS}}
	./build/selected/test_polyrel
	{{CC}} {{STRICT}} -DCAT89_TEST_HIGHS -Iinclude -Itest -o build/selected/test_rewrite_opt test/unit/test_rewrite_opt.c build/selected/libcat89.a {{HIGHS_LIBS}}
	./build/selected/test_rewrite_opt
	{{CC}} {{STRICT}} -DCAT89_TEST_HIGHS -Iinclude -Itest -o build/selected/test_opt_properties test/unit/test_opt_properties.c build/selected/libcat89.a {{HIGHS_LIBS}}
	./build/selected/test_opt_properties
	{{CC}} {{STRICT}} -DCAT89_TEST_HIGHS -Iinclude -Itest -o build/selected/test_lexopt test/unit/test_lexopt.c build/selected/libcat89.a {{HIGHS_LIBS}}
	./build/selected/test_lexopt

# Comparative correctness/performance benchmark; no HiGHS required.
bench-rewrite-conflicts: build
	{{CC}} {{STRICT}} -Iinclude bench/rewrite_opt/benchmark.c build/libcat89.a -o build/bench-rewrite-conflicts
	./build/bench-rewrite-conflicts

# Differential tests against an explicitly supplied OpenSpiel installation.
test-openspiel:
	just build-selected "game_search_native game_search_openspiel"
	{{CC}} {{STRICT}} -DCAT89_TEST_OPENSPIEL -Iinclude -c test/unit/test_game.c -o build/selected/test_game.tmp
	{{CXX}} -o build/selected/test_game build/selected/test_game.tmp build/selected/libcat89.a {{OPENSPIEL_LIBS}}
	./build/selected/test_game
	{{CC}} {{STRICT}} -DCAT89_TEST_OPENSPIEL -Iinclude -c test/unit/test_game_properties.c -o build/selected/test_game_properties.tmp
	{{CXX}} -o build/selected/test_game_properties build/selected/test_game_properties.tmp build/selected/libcat89.a {{OPENSPIEL_LIBS}}
	./build/selected/test_game_properties

# Optional Boost.Graph tests. Compile the public client as strict C89.
test-graph:
	just build-selected "graph_boost"
	{{CC}} {{STRICT}} -DCAT89_TEST_BOOST -Iinclude -Itest -c test/unit/test_graph.c -o build/selected/test_graph.tmp
	{{CXX}} -o build/selected/test_graph build/selected/test_graph.tmp build/selected/libcat89.a
	./build/selected/test_graph
