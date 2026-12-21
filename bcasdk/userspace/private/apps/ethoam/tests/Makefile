# Host-side unit tests for the ethoam suite.  Not part of the target image:
# run "make -C tests run" on the development host.
CC     ?= gcc
CFLAGS += -std=gnu99 -Wall -Wextra -g -I../include -I.

SRCS := main.c                        \
        test_bpf.c                    \
        test_parser.c                 \
        test_tlv.c                    \
        test_output.c                 \
        ../src/ethoam_common.c        \
        ../src/daemon/ethoam_tlv.c    \
        ../src/daemon/ethoam_socket.c

all: ethoam_tests

ethoam_tests: $(SRCS)
	$(CC) $(CFLAGS) -o $@ $(SRCS)

run: ethoam_tests
	./ethoam_tests

clean:
	rm -f ethoam_tests

.PHONY: all run clean
