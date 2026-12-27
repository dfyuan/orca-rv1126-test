# S4 host unit tests (tests/host). Needs only gcc (C11 + pthread), no third-party deps.
# Usage: make            (build + run all 42 UT cases)
#        make run        (run)
#        make compile    (compile only, -Werror)
#        make clean

CC ?= gcc
ROOT := ../..
BUILD := build
BIN := $(BUILD)/host_tests

SRC_DIRS := common led audio imu wifi usb battery camera
SRCS := $(foreach d,$(SRC_DIRS),$(wildcard $(ROOT)/src/$(d)/*.c))
TEST_SRCS := $(wildcard test_*.c) harness.c
INC := $(foreach d,$(SRC_DIRS),-I$(ROOT)/src/$(d)) -I$(ROOT)/src

CFLAGS := -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -pthread $(INC)
LDFLAGS := -pthread

.PHONY: all run compile clean

all: run

$(BIN): $(SRCS) $(TEST_SRCS) harness.c test_harness.h
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(SRCS) $(TEST_SRCS) -o $(BIN) $(LDFLAGS)

compile: $(BIN)

run: $(BIN)
	./$(BIN)

clean:
	rm -rf $(BUILD)
