# SPDX-License-Identifier: MIT
#
# VisualOS
#
# File: kernel/tests/Makefile
# Purpose:
#   Build and run the host-compiled kernel unit tests.
#
# Responsibilities:
#   - Compile PMM/heap sources against the host C library
#   - Run unit tests without any simulator
#
# Milestone:
#   M3 - Memory Management

###############################################################################
# Toolchain
###############################################################################

CC ?= cc

###############################################################################
# Flags
###############################################################################

CFLAGS := \
	-std=gnu11 \
	-Wall \
	-Wextra \
	-O2 \
	-I..

BUILD_DIR := build

###############################################################################
# Targets
###############################################################################

.PHONY: all run clean

all: $(BUILD_DIR)/test_pmm $(BUILD_DIR)/test_heap

run: all
	$(BUILD_DIR)/test_pmm
	$(BUILD_DIR)/test_heap

$(BUILD_DIR)/test_pmm: test_pmm.c ../memory/pmm.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD_DIR)/test_heap: test_heap.c ../memory/heap.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -rf $(BUILD_DIR)