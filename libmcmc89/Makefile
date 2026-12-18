CC ?= cc
AR ?= ar
BUILD ?= build
STD ?= c89
CFLAGS ?= -O2
CPPFLAGS ?=
LDFLAGS ?=
WARN = -Wall -Wextra -Werror -pedantic-errors -Wstrict-prototypes
COMPILE = $(CC) -std=$(STD) $(WARN) $(CPPFLAGS) -Iinclude $(CFLAGS)
CORE = $(patsubst %.c,$(BUILD)/%.o,$(wildcard core/*.c))
STDLIB = $(patsubst %.c,$(BUILD)/%.o,$(wildcard stdlib/*.c))
DIAG = $(patsubst %.c,$(BUILD)/%.o,$(wildcard extensions/diagnostics/*.c))
LIBCORE = $(BUILD)/libmcmc89.a
LIBSTD = $(BUILD)/libmcmc89-stdlib.a
LIBDIAG = $(BUILD)/libmcmc89-diagnostics.a
LIBS = $(LIBDIAG) $(LIBSTD) $(LIBCORE)
EXAMPLES = $(BUILD)/gaussian $(BUILD)/ising
TESTS = $(BUILD)/test_core $(BUILD)/test_stdlib $(BUILD)/test_diagnostics
HEADERS = $(shell find include -name '*.h')

.PHONY: all build core stdlib extensions test examples bench clean check green
all: build
build: core stdlib extensions
core: $(LIBCORE)
stdlib: $(LIBSTD) $(LIBCORE)
extensions: $(LIBDIAG) $(LIBSTD) $(LIBCORE)

$(BUILD)/%.o: %.c $(HEADERS)
	@mkdir -p $(@D)
	$(COMPILE) -c $< -o $@

$(LIBCORE): $(CORE)
	rm -f $@
	$(AR) rcs $@ $^
$(LIBSTD): $(STDLIB)
	rm -f $@
	$(AR) rcs $@ $^
$(LIBDIAG): $(DIAG)
	rm -f $@
	$(AR) rcs $@ $^

$(BUILD)/test_core: tests/core.c $(LIBCORE) $(HEADERS)
	$(COMPILE) $< $(LIBCORE) $(LDFLAGS) -o $@
$(BUILD)/test_stdlib: tests/stdlib.c $(LIBSTD) $(LIBCORE) $(HEADERS)
	$(COMPILE) $< $(LIBSTD) $(LIBCORE) $(LDFLAGS) -lm -o $@
$(BUILD)/test_diagnostics: tests/diagnostics.c $(LIBS) $(HEADERS)
	$(COMPILE) $< $(LIBS) $(LDFLAGS) -lm -o $@

$(BUILD)/gaussian: examples/gaussian.c $(LIBSTD) $(LIBCORE) $(HEADERS)
	$(COMPILE) $< $(LIBSTD) $(LIBCORE) $(LDFLAGS) -lm -o $@
$(BUILD)/ising: examples/ising.c $(LIBSTD) $(LIBCORE) $(HEADERS)
	$(COMPILE) $< $(LIBSTD) $(LIBCORE) $(LDFLAGS) -lm -o $@
$(BUILD)/benchmark: benchmarks/gaussian.c $(LIBS) $(HEADERS)
	$(COMPILE) $< $(LIBS) $(LDFLAGS) -lm -o $@

test: $(TESTS)
	$(BUILD)/test_core
	$(BUILD)/test_stdlib
	$(BUILD)/test_diagnostics
examples: $(EXAMPLES)
bench: $(BUILD)/benchmark
	$(BUILD)/benchmark
check: test examples
	$(BUILD)/gaussian
	$(BUILD)/ising

# Set C23=c23 on compilers supporting the final spelling.
C23 ?= c2x
green:
	$(MAKE) BUILD=build/gcc-c89 CC=gcc STD=c89 check
	$(MAKE) BUILD=build/clang-c89 CC=clang STD=c89 check
	$(MAKE) BUILD=build/gcc-c23 CC=gcc STD=$(C23) check
	$(MAKE) BUILD=build/clang-c23 CC=clang STD=$(C23) check
	$(MAKE) BUILD=build/sanitize CC=clang STD=c89 CFLAGS="-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer" LDFLAGS="-fsanitize=address,undefined" check
clean:
	rm -rf build
