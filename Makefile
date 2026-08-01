CC ?= gcc
AR ?= ar

PLATFORM ?= native
EXEEXT :=
SHARED_EXT := so
ifeq ($(PLATFORM),windows)
  EXEEXT := .exe
  SHARED_EXT := dll
endif

BUILD_DIR := build/gcc/$(PLATFORM)
BIN_DIR := $(BUILD_DIR)/binaries
TEST_DIR := $(BUILD_DIR)/tests
LIB_DIR := $(BUILD_DIR)/libs
OBJ_DIR := $(BUILD_DIR)/obj

CFLAGS ?= -std=c99 -Wall -Wextra
CPPFLAGS ?= -Isrc
LDFLAGS ?=
LDLIBS ?= -lm

LIB_SRC := src/open_pid.c
LIB_OBJ := $(OBJ_DIR)/open_pid.o
STATIC_LIB := $(LIB_DIR)/libopenpid.a
TEST_EXE := $(TEST_DIR)/test_pid$(EXEEXT)

ifeq ($(PLATFORM),windows)
  SHARED_LIB := $(BIN_DIR)/OpenPID.$(SHARED_EXT)
  IMPORT_LIB := $(LIB_DIR)/libopenpid.dll.a
  SHARED_BUILD_FLAGS := -DOPENPID_SHARED -DBUILD_LIB_SHARED
  SHARED_EXAMPLE_FLAGS := -DOPENPID_SHARED
  SHARED_LINK := $(IMPORT_LIB)
else
  SHARED_LIB := $(LIB_DIR)/libopenpid.$(SHARED_EXT)
  IMPORT_LIB :=
  SHARED_BUILD_FLAGS :=
  SHARED_EXAMPLE_FLAGS :=
  SHARED_LINK := -L$(LIB_DIR) -lopenpid -Wl,-rpath,'$$ORIGIN/../libs'
endif

EXAMPLE_SRCS := $(wildcard examples-gnuplot/*.c)
EXAMPLE_BINS := $(patsubst examples-gnuplot/%.c,$(BIN_DIR)/%$(EXEEXT),$(EXAMPLE_SRCS))

.PHONY: all lib shared tests run-tests examples clean clean-all help

all: lib shared tests examples

lib: $(STATIC_LIB)

shared: $(SHARED_LIB)

tests: $(TEST_EXE)

run-tests: tests
	$(TEST_EXE)

examples: $(EXAMPLE_BINS)

$(OBJ_DIR):
ifeq ($(PLATFORM),windows)
	if not exist "$(subst /,\,$@)" mkdir "$(subst /,\,$@)"
else
	mkdir -p $(OBJ_DIR)
endif

$(BIN_DIR):
ifeq ($(PLATFORM),windows)
	if not exist "$(subst /,\,$@)" mkdir "$(subst /,\,$@)"
else
	mkdir -p $(BIN_DIR)
endif

$(TEST_DIR):
ifeq ($(PLATFORM),windows)
	if not exist "$(subst /,\,$@)" mkdir "$(subst /,\,$@)"
else
	mkdir -p $(TEST_DIR)
endif

$(LIB_DIR):
ifeq ($(PLATFORM),windows)
	if not exist "$(subst /,\,$@)" mkdir "$(subst /,\,$@)"
else
	mkdir -p $(LIB_DIR)
endif

$(LIB_OBJ): $(LIB_SRC) src/open_pid.h | $(OBJ_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $(LIB_SRC) -o $@

$(STATIC_LIB): $(LIB_OBJ) | $(LIB_DIR)
	$(AR) rcs $@ $^

$(SHARED_LIB): $(LIB_SRC) src/open_pid.h | $(LIB_DIR) $(BIN_DIR)
ifeq ($(PLATFORM),windows)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SHARED_BUILD_FLAGS) -shared $(LIB_SRC) -o $@ -Wl,--out-implib,$(IMPORT_LIB) $(LDFLAGS) $(LDLIBS)
else
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SHARED_BUILD_FLAGS) -shared $(LIB_SRC) -o $@ $(LDFLAGS) $(LDLIBS)
endif

$(TEST_EXE): tests/test_pid.c $(LIB_SRC) src/open_pid.h | $(TEST_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LIB_SRC) tests/test_pid.c -o $@ $(LDFLAGS) $(LDLIBS)

$(BIN_DIR)/%$(EXEEXT): examples-gnuplot/%.c $(SHARED_LIB) src/open_pid.h | $(BIN_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SHARED_EXAMPLE_FLAGS) $< -o $@ $(LDFLAGS) $(SHARED_LINK) $(LDLIBS)

clean:
ifeq ($(PLATFORM),windows)
	if exist "$(subst /,\,$(BUILD_DIR))" rmdir /s /q "$(subst /,\,$(BUILD_DIR))"
else
	rm -rf $(BUILD_DIR)
endif

clean-all:
ifeq ($(PLATFORM),windows)
	if exist build rmdir /s /q build
else
	rm -rf build
endif

help:
	@echo "OpenPID Make targets:"
	@echo "  all        Build static/shared libs, tests, and examples"
	@echo "  lib        Build static library"
	@echo "  shared     Build shared library"
	@echo "  tests      Build unit tests"
	@echo "  run-tests  Build and run unit tests"
	@echo "  examples   Build examples-gnuplot programs"
	@echo "  clean      Remove build/gcc/$(PLATFORM)"
	@echo "  clean-all  Remove build/"
