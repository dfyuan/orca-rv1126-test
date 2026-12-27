# S4 host unit tests (tests/host). Needs only gcc (C11 + pthread), no third-party deps.
# Usage: make            (build + run all 42 UT cases)
#        make run        (run)
#        make compile    (compile only, -Werror)
#        make clean

CC ?= gcc
ROOT := ../..
BUILD := build
BIN := $(BUILD)/host_tests
FI_BIN := $(BUILD)/fault_inj

SRC_DIRS := common led audio imu wifi usb battery camera
SRCS := $(foreach d,$(SRC_DIRS),$(wildcard $(ROOT)/src/$(d)/*.c))
TEST_SRCS := $(wildcard test_*.c) harness.c
INC := $(foreach d,$(SRC_DIRS),-I$(ROOT)/src/$(d)) -I$(ROOT)/src

CFLAGS := -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -pthread $(INC)
LDFLAGS := -pthread

.PHONY: all run compile fault_inj clean

all: run

$(BIN): $(SRCS) $(TEST_SRCS) harness.c test_harness.h
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(SRCS) $(TEST_SRCS) -o $(BIN) $(LDFLAGS)

compile: $(BIN)

run: $(BIN)
	./$(BIN)

# S5 host fault-injection driver (separate binary; not part of the 42 UT run).
fault_inj: $(FI_BIN)
	./$(FI_BIN)

$(FI_BIN): $(SRCS) fault_inj_main.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(SRCS) fault_inj_main.c -o $(FI_BIN) $(LDFLAGS)

clean:
	rm -rf $(BUILD)
