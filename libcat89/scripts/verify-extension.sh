#!/bin/sh
set -eu
# Self-contained verification of the extension branch using a C toolchain.
# CC=clang CSTD=c23 sh scripts/verify-extension.sh
# WITH_Z3=1 SANITIZE=1 sh scripts/verify-extension.sh
cd "$(dirname "$0")/.."
cc=${CC:-cc}
cxx=${CXX:-c++}
ar=${AR:-ar}
cxxflags="-std=c++17 -pedantic-errors -Wall -Wextra -Werror"
std=${CSTD:-c89}
flags="-std=$std -pedantic-errors -Wall -Wextra -Werror -Wconversion -Wsign-conversion -Wstrict-prototypes -Wmissing-prototypes -Wold-style-definition -Wundef -Wshadow -Wformat=2 -Wno-long-long"
case "${SANITIZE:-0}" in
    0) ;;
    1) flags="$flags -fsanitize=address,undefined -fno-omit-frame-pointer -g"
       cxxflags="$cxxflags -fsanitize=address,undefined -fno-omit-frame-pointer -g"
       ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=1}
       export ASAN_OPTIONS ;;
    *) exit 2 ;;
esac
out="build/verify"
mkdir -p "$out"
# Deliberate shell word splitting permits additive compiler flags.
compile() {
    # shellcheck disable=SC2086
    "$cc" $flags ${CFLAGS:-} "$@"
}
link() {
    # shellcheck disable=SC2086
    "$cc" $flags ${CFLAGS:-} "$@" ${LDFLAGS:-}
}
build() {
    profile=$1
    shift
    dir="$out/$profile"
    mkdir -p "$dir"
    rm -f "$dir"/*.o "$dir/libcat89.a"
    sources=$(sh scripts/source-files "$profile" "$@")
    for f in $sources; do
        name=$(basename "$f")
        name=${name%.*}
        case "$f" in
            *.cpp)
                # shellcheck disable=SC2086
                "$cxx" $cxxflags ${CXXFLAGS:-} ${BOOST_CXXFLAGS:-} -Iinclude -c "$f" -o "$dir/$name.o"
                continue ;;
        esac
        case "$f" in
            extensions/solver_z3/*) extra=${Z3_CFLAGS:-} ;;
            extensions/solver_highs/*) extra=${HIGHS_CFLAGS:--isystem /usr/include/highs} ;;
            *) extra="" ;;
        esac
        # shellcheck disable=SC2086
        case "$profile" in standard|selected) hooks=-DCAT89_TESTING ;; *) hooks="" ;; esac
        # shellcheck disable=SC2086
        compile $extra $hooks -Iinclude -Isrc -c "$f" -o "$dir/$name.o"
    done
    "$ar" rcs "$dir/libcat89.a" "$dir"/*.o
}
sh scripts/test-extension-layout.sh
# Compile and link each source object, including unreferenced ones, to
# detect forbidden unresolved dependencies in the smaller profiles.
for profile in core foundation; do
    build "$profile"
    dir="$out/$profile"
    link -Iinclude -Itest test/unit/test_extension.c "$dir"/*.o -o "$dir/test_extension"
    "$dir/test_extension"
done
build standard
dir="$out/standard"
for h in include/cat89.h include/cat89/*.h; do
    compile -Iinclude -x c -include "$h" -c /dev/null -o /dev/null
done
mkdir -p "$dir/fixtures"
rm -f "$dir"/fixtures/*.o "$dir/fixtures.a"
for f in test/fixtures/*.c; do
    name=$(basename "$f" .c)
    compile -Wno-unused-function -Iinclude -Isrc -Itest/fixtures -c "$f" -o "$dir/fixtures/$name.o"
done
"$ar" rcs "$dir/fixtures.a" "$dir"/fixtures/*.o
for f in test/smoke.c test/unit/test_*.c; do
    name=$(basename "$f" .c)
    printf 'VERIFY %s\n' "$name"
    link -Wno-unused-function -Iinclude -Isrc -Itest -Itest/unit -Itest/fixtures "$f" "$dir/fixtures.a" "$dir/libcat89.a" -o "$dir/$name"
    "$dir/$name"
done
if [ "${WITH_Z3:-0}" = 1 ]; then
    build selected finset_query acset_query solver_native solver_z3
    dir="$out/selected"
    for name in constraint finset_query acset; do
        printf 'VERIFY Z3 %s\n' "$name"
        # shellcheck disable=SC2086
        link -DCAT89_TEST_Z3 -Iinclude -Itest "test/unit/test_$name.c" "$dir/libcat89.a" ${Z3_LIBS:--lz3} -o "$dir/test_$name"
        "$dir/test_$name"
    done
fi
if [ "${WITH_HIGHS:-0}" = 1 ]; then
    build selected polyrel networkopt rewrite_opt lexopt solver_highs
    dir="$out/selected"
    # shellcheck disable=SC2086
    link -DCAT89_TEST_HIGHS -Iinclude -Itest test/unit/test_optimization.c "$dir/libcat89.a" ${HIGHS_LIBS:--lhighs} -o "$dir/test_optimization"
    "$dir/test_optimization"
    # shellcheck disable=SC2086
    link -DCAT89_TEST_HIGHS -Iinclude -Itest test/unit/test_networkopt.c "$dir/libcat89.a" ${HIGHS_LIBS:--lhighs} -o "$dir/test_networkopt"
    "$dir/test_networkopt"
    # shellcheck disable=SC2086
    link -DCAT89_TEST_HIGHS -Iinclude -Itest test/unit/test_polyrel.c "$dir/libcat89.a" ${HIGHS_LIBS:--lhighs} -o "$dir/test_polyrel"
    "$dir/test_polyrel"
    # shellcheck disable=SC2086
    link -DCAT89_TEST_HIGHS -Iinclude -Itest test/unit/test_rewrite_opt.c "$dir/libcat89.a" ${HIGHS_LIBS:--lhighs} -o "$dir/test_rewrite_opt"
    "$dir/test_rewrite_opt"
    # shellcheck disable=SC2086
    link -DCAT89_TEST_HIGHS -Iinclude -Itest test/unit/test_opt_properties.c "$dir/libcat89.a" ${HIGHS_LIBS:--lhighs} -o "$dir/test_opt_properties"
    "$dir/test_opt_properties"
    # shellcheck disable=SC2086
    link -DCAT89_TEST_HIGHS -Iinclude -Itest test/unit/test_lexopt.c "$dir/libcat89.a" ${HIGHS_LIBS:--lhighs} -o "$dir/test_lexopt"
    "$dir/test_lexopt"
fi
if [ "${BENCH_REWRITE:-0}" = 1 ]; then
    dir="$out/standard"
    link -Iinclude bench/rewrite_opt/benchmark.c "$dir/libcat89.a" -o "$dir/bench_rewrite_conflicts"
    "$dir/bench_rewrite_conflicts"
fi
if [ "${WITH_BOOST:-0}" = 1 ]; then
    build selected graph_boost
    dir="$out/selected"
    printf 'VERIFY Boost.Graph\n'
    compile -DCAT89_TEST_BOOST -Iinclude -Itest -c test/unit/test_graph.c -o "$dir/test_graph.tmp"
    # shellcheck disable=SC2086
    "$cxx" $cxxflags ${CXXFLAGS:-} "$dir/test_graph.tmp" "$dir/libcat89.a" ${LDFLAGS:-} -o "$dir/test_graph"
    "$dir/test_graph"
fi
printf 'Extension verification completed: compiler=%s standard=%s\n' "$cc" "$std"
