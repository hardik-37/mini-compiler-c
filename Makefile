# Makefile for minic, a small C compiler that emits LLVM IR.
#
# Usage:
#   make              build build/minic (build/minic.exe on Windows)
#   make run          compile examples/hello.mc to build/hello.exe and run it
#   make run SRC=examples/primes.mc   the same for another program
#   make test         run tests/run_tests.py (if it exists)
#   make clean        delete build/
#   make SAN=         build without sanitizers
#   make CC=gcc SAN=  build with gcc (old MinGW gcc has no ASan)
#
# Works with GNU make in a POSIX shell (Git Bash, Linux, macOS) and with
# mingw32-make started from cmd.exe or PowerShell.

CC ?= clang
# GNU make predefines CC=cc, so "?=" would never pick clang. Use clang
# unless CC was given on the command line or in the environment.
ifeq ($(origin CC),default)
CC = clang
endif

CFLAGS ?= -std=c11 -Wall -Wextra -g

# Sanitizers: AddressSanitizer + UndefinedBehaviorSanitizer.
# Turn them off with:  make SAN=
# Notes for Windows:
#  - ASan with clang on Windows usually needs the MSVC toolchain
#    (clang targeting x86_64-pc-windows-msvc, Visual Studio Build Tools
#    installed); the MinGW target often has no ASan runtime.
#  - If the UBSan runtime library is missing, add -fsanitize-trap=undefined
#    so UB traps (crashes) instead of needing the runtime, e.g.
#      make SAN="-fsanitize=address,undefined -fsanitize-trap=undefined"
SAN ?= -fsanitize=address,undefined

# ---- Platform / shell detection -------------------------------------------

ifeq ($(OS),Windows_NT)
EXE := .exe
# MSVC headers mark standard C functions (strcpy, fopen...) as deprecated.
CFLAGS += -D_CRT_SECURE_NO_WARNINGS
else
EXE :=
endif

# Which shell will run the recipes? cmd.exe keeps the quotes in  echo "x",
# a POSIX shell strips them. This is reliable for mingw32-make, which uses
# sh.exe if it finds one on PATH and cmd.exe otherwise.
ifeq ($(shell echo "x"),x)
POSIX_SHELL := 1
endif

ifdef POSIX_SHELL
MKDIR_BUILD = mkdir -p $(BUILD)
RM_BUILD    = rm -rf $(BUILD)
RUN_BIN     = ./$(TARGET)
FIX_PATH    = $(1)
RUN_FILE    = ./$(1)
else
MKDIR_BUILD = if not exist $(BUILD) mkdir $(BUILD)
RM_BUILD    = if exist $(BUILD) rmdir /s /q $(BUILD)
RUN_BIN     = $(subst /,\,$(TARGET))
FIX_PATH    = $(subst /,\,$(1))
RUN_FILE    = $(subst /,\,$(1))
endif

# ---- Files ----------------------------------------------------------------

BUILD  := build
SRCS   := $(wildcard src/*.c)
OBJS   := $(patsubst src/%.c,$(BUILD)/%.o,$(SRCS))
DEPS   := $(OBJS:.o=.d)
TARGET := $(BUILD)/minic$(EXE)

# The program that `make run` compiles. build/NAME.ll is the IR minic
# writes, and build/NAME(.exe) is what clang makes from it. clang is the
# backend even when CC=gcc builds minic itself, so it has its own variable.
SRC     ?= examples/hello.mc
PROG    := $(BUILD)/$(basename $(notdir $(SRC)))
IRCC    ?= clang
IRFLAGS ?= -Wno-override-module

# ---- Targets --------------------------------------------------------------

.PHONY: all run test clean

all: $(TARGET)

# Link. Sanitizer flags are needed here too, to pull in their runtimes.
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(SAN) -o $@ $^

# Compile one .c into build/X.o. -MMD -MP writes build/X.d so a changed
# header triggers a rebuild of the files that include it.
$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CC) $(CFLAGS) $(SAN) -MMD -MP -c $< -o $@

# Create build/ automatically (order-only prerequisite above).
$(BUILD):
	$(MKDIR_BUILD)

# minic: .mc -> .ll, then clang: .ll -> .exe, then run it.
run: $(TARGET)
	$(RUN_BIN) $(call FIX_PATH,$(SRC)) -o $(call FIX_PATH,$(PROG).ll)
	$(IRCC) $(IRFLAGS) $(call FIX_PATH,$(PROG).ll) -o $(call FIX_PATH,$(PROG)$(EXE))
	$(call RUN_FILE,$(PROG)$(EXE))

test: $(TARGET)
ifneq ($(wildcard tests/run_tests.py),)
	python $(call FIX_PATH,tests/run_tests.py)
else
	@echo No tests yet: tests/run_tests.py does not exist.
endif

clean:
	$(RM_BUILD)

-include $(DEPS)
