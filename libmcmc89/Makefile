.POSIX:

CC = cc
AR = ar
BUILD = build
STD = c89
CFLAGS = -O2
CPPFLAGS = 
LDFLAGS = 
WARN = -Wall -Wextra -Werror -pedantic-errors -Wstrict-prototypes
COMPILE = $(CC) -std=$(STD) $(WARN) $(CPPFLAGS) -Iinclude $(CFLAGS)
CORE = $(BUILD)/core/core.o
STDLIB = $(BUILD)/stdlib/adapt.o \
    $(BUILD)/stdlib/compose.o \
    $(BUILD)/stdlib/gibbs.o \
    $(BUILD)/stdlib/hmc.o \
    $(BUILD)/stdlib/metric.o \
    $(BUILD)/stdlib/metropolis.o \
    $(BUILD)/stdlib/rng.o \
    $(BUILD)/stdlib/slice.o \
    $(BUILD)/stdlib/state.o \
    $(BUILD)/stdlib/statistics.o \
    $(BUILD)/stdlib/transform.o \
    $(BUILD)/stdlib/vector.o
DIAG = $(BUILD)/extensions/diagnostics/diagnostics.o
LIBCORE = $(BUILD)/libmcmc89.a
LIBSTD = $(BUILD)/libmcmc89-stdlib.a
LIBDIAG = $(BUILD)/libmcmc89-diagnostics.a
LIBS = $(LIBDIAG) $(LIBSTD) $(LIBCORE)
EXAMPLES = $(BUILD)/gaussian $(BUILD)/ising
TESTS = $(BUILD)/test_core $(BUILD)/test_stdlib $(BUILD)/test_diagnostics
HEADERS = include/mcmc89.h \
    include/mcmc89/extensions/diagnostics.h \
    include/mcmc89/stdlib.h \
    include/mcmc89/stdlib/adapt.h \
    include/mcmc89/stdlib/compose.h \
    include/mcmc89/stdlib/gibbs.h \
    include/mcmc89/stdlib/hmc.h \
    include/mcmc89/stdlib/metropolis.h \
    include/mcmc89/stdlib/rng.h \
    include/mcmc89/stdlib/slice.h \
    include/mcmc89/stdlib/state.h \
    include/mcmc89/stdlib/statistics.h \
    include/mcmc89/stdlib/transform.h \
    include/mcmc89/stdlib/vector.h

all: FORCE build
build: FORCE core stdlib extensions
core: FORCE $(LIBCORE)
stdlib: FORCE $(LIBSTD) $(LIBCORE)
extensions: FORCE $(LIBDIAG) $(LIBSTD) $(LIBCORE)

$(BUILD)/core/core.o: core/core.c $(HEADERS) Makefile
	mkdir -p $(BUILD)/core
	$(COMPILE) -c core/core.c -o $@

$(BUILD)/stdlib/adapt.o: stdlib/adapt.c $(HEADERS) Makefile
	mkdir -p $(BUILD)/stdlib
	$(COMPILE) -c stdlib/adapt.c -o $@

$(BUILD)/stdlib/compose.o: stdlib/compose.c $(HEADERS) Makefile
	mkdir -p $(BUILD)/stdlib
	$(COMPILE) -c stdlib/compose.c -o $@

$(BUILD)/stdlib/gibbs.o: stdlib/gibbs.c $(HEADERS) Makefile
	mkdir -p $(BUILD)/stdlib
	$(COMPILE) -c stdlib/gibbs.c -o $@

$(BUILD)/stdlib/hmc.o: stdlib/hmc.c $(HEADERS) Makefile
	mkdir -p $(BUILD)/stdlib
	$(COMPILE) -c stdlib/hmc.c -o $@

$(BUILD)/stdlib/metric.o: stdlib/metric.c $(HEADERS) Makefile
	mkdir -p $(BUILD)/stdlib
	$(COMPILE) -c stdlib/metric.c -o $@

$(BUILD)/stdlib/metropolis.o: stdlib/metropolis.c $(HEADERS) Makefile
	mkdir -p $(BUILD)/stdlib
	$(COMPILE) -c stdlib/metropolis.c -o $@

$(BUILD)/stdlib/rng.o: stdlib/rng.c $(HEADERS) Makefile
	mkdir -p $(BUILD)/stdlib
	$(COMPILE) -c stdlib/rng.c -o $@

$(BUILD)/stdlib/slice.o: stdlib/slice.c $(HEADERS) Makefile
	mkdir -p $(BUILD)/stdlib
	$(COMPILE) -c stdlib/slice.c -o $@

$(BUILD)/stdlib/state.o: stdlib/state.c $(HEADERS) Makefile
	mkdir -p $(BUILD)/stdlib
	$(COMPILE) -c stdlib/state.c -o $@

$(BUILD)/stdlib/statistics.o: stdlib/statistics.c $(HEADERS) Makefile
	mkdir -p $(BUILD)/stdlib
	$(COMPILE) -c stdlib/statistics.c -o $@

$(BUILD)/stdlib/transform.o: stdlib/transform.c $(HEADERS) Makefile
	mkdir -p $(BUILD)/stdlib
	$(COMPILE) -c stdlib/transform.c -o $@

$(BUILD)/stdlib/vector.o: stdlib/vector.c $(HEADERS) Makefile
	mkdir -p $(BUILD)/stdlib
	$(COMPILE) -c stdlib/vector.c -o $@

$(BUILD)/extensions/diagnostics/diagnostics.o: extensions/diagnostics/diagnostics.c $(HEADERS) Makefile
	mkdir -p $(BUILD)/extensions/diagnostics
	$(COMPILE) -c extensions/diagnostics/diagnostics.c -o $@

$(LIBCORE): $(CORE)
	rm -f $@
	$(AR) -rcs $@ $(CORE)
$(LIBSTD): $(STDLIB)
	rm -f $@
	$(AR) -rcs $@ $(STDLIB)
$(LIBDIAG): $(DIAG)
	rm -f $@
	$(AR) -rcs $@ $(DIAG)

$(BUILD)/test_core: tests/core.c $(LIBCORE) $(HEADERS) Makefile
	$(COMPILE) tests/core.c $(LIBCORE) $(LDFLAGS) -o $@
$(BUILD)/test_stdlib: tests/stdlib.c $(LIBSTD) $(LIBCORE) $(HEADERS) Makefile
	$(COMPILE) tests/stdlib.c $(LIBSTD) $(LIBCORE) $(LDFLAGS) -lm -o $@
$(BUILD)/test_diagnostics: tests/diagnostics.c $(LIBS) $(HEADERS) Makefile
	$(COMPILE) tests/diagnostics.c $(LIBS) $(LDFLAGS) -lm -o $@

$(BUILD)/gaussian: examples/gaussian.c $(LIBSTD) $(LIBCORE) $(HEADERS) Makefile
	$(COMPILE) examples/gaussian.c $(LIBSTD) $(LIBCORE) $(LDFLAGS) -lm -o $@
$(BUILD)/ising: examples/ising.c $(LIBSTD) $(LIBCORE) $(HEADERS) Makefile
	$(COMPILE) examples/ising.c $(LIBSTD) $(LIBCORE) $(LDFLAGS) -lm -o $@
$(BUILD)/benchmark: benchmarks/gaussian.c $(LIBS) $(HEADERS) Makefile
	$(COMPILE) benchmarks/gaussian.c $(LIBS) $(LDFLAGS) -lm -o $@

test: FORCE $(TESTS)
	$(BUILD)/test_core
	$(BUILD)/test_stdlib
	$(BUILD)/test_diagnostics
examples: FORCE $(EXAMPLES)
bench: FORCE $(BUILD)/benchmark
	$(BUILD)/benchmark
check: FORCE test examples
	$(BUILD)/gaussian
	$(BUILD)/ising

# Override C23=c2x only for older compilers.
C23 = c23
green: FORCE
	$(MAKE) BUILD=build/gcc-c89 CC=gcc STD=c89 check
	$(MAKE) BUILD=build/clang-c89 CC=clang STD=c89 check
	$(MAKE) BUILD=build/gcc-c23 CC=gcc STD=$(C23) check
	$(MAKE) BUILD=build/clang-c23 CC=clang STD=$(C23) check
	$(MAKE) BUILD=build/sanitize CC=clang STD=c89 CFLAGS="-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer" LDFLAGS="-fsanitize=address,undefined" check
clean: FORCE
	rm -rf "$(BUILD)"

# POSIX.1-2017 force target (no .PHONY extension).
FORCE:

sanitize: FORCE
	ASAN_OPTIONS=halt_on_error=1:detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 $(MAKE) BUILD=build/sanitize CFLAGS="-O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer" LDFLAGS="-fsanitize=address,undefined" check
