CC ?= cc
CXX ?= c++
AR ?= ar
CSTD ?= c89
CXXSTD ?= c++98
CFLAGS ?= -O2
CXXFLAGS ?= -O2
WARN = -Wall -Wextra -Werror -pedantic-errors
CFLAGS_ALL = $(CPPFLAGS) $(CFLAGS) $(WARN) -std=$(CSTD) -Iinclude -Ibuild
CXXFLAGS_ALL = $(CPPFLAGS) $(CXXFLAGS) $(WARN) -std=$(CXXSTD) -Iinclude -Ibuild

PYTHON ?= python3
UNICODE89_DIR ?= ../libunicode89
WITH_UNICODE89 ?= 0
ifeq ($(WITH_UNICODE89),1)
CPPFLAGS += -DRE89_WITH_UNICODE89 -I$(UNICODE89_DIR)/include
LDLIBS += $(UNICODE89_DIR)/build/libunicode89.a
endif

OBJECTS = build/compiler.o build/runtime.o build/emit.o build/lexer.o

.PHONY: all test check clean test-derivatives test-private
all: build/libre89.a build/re89c

build:
	mkdir -p build

build/%.o: src/%.c src/private.h include/re89.h include/re89_lexer.h include/re89_dfa.h | build
	$(CC) $(CFLAGS_ALL) -c $< -o $@

build/libre89.a: $(OBJECTS)
	$(RM) $@
	$(AR) rcs $@ $^

build/re89c: tools/re89c.c build/libre89.a
	$(CC) $(CFLAGS_ALL) $(LDFLAGS) $^ $(LDLIBS) -o $@

build/direct.c: examples/test.re89 build/re89c
	build/re89c --name direct --header build/direct.h $< -o $@

build/table.c: examples/test.re89 build/re89c
	build/re89c --backend=table --name table --header build/table.h $< -o $@

build/direct.o: build/direct.c
	$(CC) $(CFLAGS_ALL) -c $< -o $@

build/table.o: build/table.c
	$(CC) $(CFLAGS_ALL) -c $< -o $@

build/test: tests/test.c build/libre89.a build/direct.o build/table.o
	$(CC) $(CFLAGS_ALL) $(LDFLAGS) $^ $(LDLIBS) -o $@

build/cxx: tests/cxx.cpp build/libre89.a build/direct.o
	$(CXX) $(CXXFLAGS_ALL) $(LDFLAGS) $^ $(LDLIBS) -o $@

build/json.c: examples/json.re89 build/re89c
	build/re89c --name json --header build/json.h $< -o $@

build/json.o: build/json.c
	$(CC) $(CFLAGS_ALL) -c $< -o $@

test: build/test build/cxx build/json.o test-derivatives test-private
	build/test
	build/cxx
	$(PYTHON) tests/output_permissions.py build/re89c examples/test.re89

check: test

clean:
	rm -rf build

build/probe: tests/probe.c build/libre89.a
	$(CC) $(CFLAGS_ALL) $(LDFLAGS) $^ $(LDLIBS) -o $@

test-derivatives: build/probe
	$(PYTHON) tests/derivatives.py build/probe

build/private-test: tests/private.c build/libre89.a
	$(CC) $(CFLAGS_ALL) -Isrc $(LDFLAGS) $^ $(LDLIBS) -o $@

test-private: build/private-test
	build/private-test

# All optional integrations leave sibling parser cores unchanged.
ELL189_DIR ?= ../libell189
VPPG89_DIR ?= ../libvppg89
FLOYD89_DIR ?= ../libfloyd89
.PHONY: integration-test
build/integration-ell189: examples/integration/ell189.c build/libre89.a
	$(CC) $(CFLAGS_ALL) -I$(ELL189_DIR)/include $(LDFLAGS) $^ $(ELL189_DIR)/build/libell189.a $(LDLIBS) -o $@
build/integration-vppg89: examples/integration/vppg89.c build/libre89.a
	$(CC) $(CFLAGS_ALL) -I$(VPPG89_DIR)/include $(LDFLAGS) $^ $(VPPG89_DIR)/build/libvppg89.a $(LDLIBS) -o $@
build/integration-floyd89: examples/integration/floyd89.c build/libre89.a
	$(CC) $(CFLAGS_ALL) -I$(FLOYD89_DIR)/include $(LDFLAGS) $^ $(FLOYD89_DIR)/build/libfloyd89_grammar.a $(FLOYD89_DIR)/build/libfloyd89.a $(LDLIBS) -o $@
integration-test: build/integration-ell189 build/integration-vppg89 build/integration-floyd89
	build/integration-ell189
	build/integration-vppg89
	build/integration-floyd89

RE2C ?= re2c
PKG_CONFIG ?= pkg-config
ROUNDS ?= 100000
.PHONY: benchmark benchmark-re2c benchmark-re2
build/bench_direct.c: benchmarks/pattern.re89 build/re89c
	build/re89c --name bench_direct --header build/bench_direct.h $< -o $@
build/bench_table.c: benchmarks/pattern.re89 build/re89c
	build/re89c --backend=table --name bench_table --header build/bench_table.h $< -o $@
build/bench_direct.o: build/bench_direct.c
	$(CC) $(CFLAGS_ALL) -c $< -o $@
build/bench_table.o: build/bench_table.c
	$(CC) $(CFLAGS_ALL) -c $< -o $@
build/benchmark: benchmarks/bench.c build/libre89.a build/bench_direct.o build/bench_table.o
	$(CC) $(CFLAGS_ALL) $(LDFLAGS) $^ $(LDLIBS) -o $@
benchmark: build/benchmark
	build/benchmark $(ROUNDS)
build/bench_re2c.c: benchmarks/re2c.re | build
	$(RE2C) -o $@ $<
build/bench_re2c.o: build/bench_re2c.c
	$(CC) $(CFLAGS_ALL) -c $< -o $@
build/benchmark-re2c: benchmarks/bench.c build/libre89.a build/bench_direct.o build/bench_table.o build/bench_re2c.o
	$(CC) $(CFLAGS_ALL) -DWITH_RE2C $(LDFLAGS) $^ $(LDLIBS) -o $@
benchmark-re2c: build/benchmark-re2c
	build/benchmark-re2c $(ROUNDS)
build/benchmark-re2: benchmarks/re2.cpp benchmarks/corpus.h | build
	$(CXX) $(CXXFLAGS) -std=c++17 $(LDFLAGS) $< $$($(PKG_CONFIG) --cflags --libs re2) -o $@
benchmark-re2: build/benchmark-re2
	build/benchmark-re2 $(ROUNDS)
