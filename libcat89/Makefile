# Convenience Makefile delegating to just.
PROFILE ?= standard
EXTENSIONS ?=

.PHONY: all build test green check clean
all: build

build:
ifneq ($(strip $(EXTENSIONS)),)
	just build-selected "$(EXTENSIONS)"
else ifeq ($(PROFILE),core)
	just build-core
else ifeq ($(PROFILE),foundation)
	just build-foundation
else ifeq ($(PROFILE),standard)
	just build
else ifeq ($(PROFILE),full)
	just build-full
else
	$(error Unknown PROFILE=$(PROFILE))
endif

test:
ifneq ($(strip $(EXTENSIONS)),)
	just test-selected "$(EXTENSIONS)"
else ifeq ($(PROFILE),core)
	just test-core
else ifeq ($(PROFILE),foundation)
	just test-foundation
else ifeq ($(PROFILE),standard)
	just test
else
	$(error Use PROFILE=standard for the full bundled regression suite)
endif

green:
	just green

check:
	just check

clean:
	just clean
