CC       = gcc
CFLAGS   = -Wall -Wextra -Werror -std=c99 -I../includes -I.
LDFLAGS  = -L../dist -lgenome -lm

COMMON   = lw_greedy.c

all: test benchmark

../dist/libgenome.a:
	$(MAKE) -C ..

test: ../dist/libgenome.a lw_greedy_test.c $(COMMON)
	$(CC) $(CFLAGS) lw_greedy_test.c $(COMMON) $(LDFLAGS) -o lw_greedy_test

benchmark: ../dist/libgenome.a lw_benchmark.c $(COMMON)
	$(CC) $(CFLAGS) lw_benchmark.c $(COMMON) $(LDFLAGS) -o lw_benchmark

run-test: test
	./lw_greedy_test

clean:
	rm -f lw_greedy_test lw_benchmark

.PHONY: all test benchmark run-test clean
