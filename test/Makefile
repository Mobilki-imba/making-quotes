# Userspace tests for the stockfeed kernel module.

PROJECT_ROOT := $(abspath ..)
OUT          := output

ifeq ($(shell command -v $(CC) 2>/dev/null),)
$(error CC='$(CC)' not found in PATH; set CC explicitly, e.g. make CC=gcc)
endif

CFLAGS       := -Wall -Wextra -std=c11 -DPROJECT_ROOT=\"$(PROJECT_ROOT)\"
LDFLAGS      :=
BIN          := $(OUT)/stockfeed_test

SRCS := test_main.c test_common.c test_load.c test_read.c test_json.c
OBJS := $(addprefix $(OUT)/,$(SRCS:.c=.o))

.PHONY: all clean run

all: $(BIN)

$(OUT):
	mkdir -p $@

$(OUT)/%.o: %.c test_common.h | $(OUT)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BIN): $(OBJS) | $(OUT)
	$(CC) $(LDFLAGS) -o $@ $^

clean:
	rm -rf $(OUT)

run: $(BIN)
	sudo ./$(BIN)
