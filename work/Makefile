CC       = gcc
CFLAGS   = -Wall -Wextra -Werror -std=c99 -I../includes -I.
LDFLAGS  = -L../dist -lgenome -lm

COMMON   = lw_greedy.c
LWS      = lws_exact.c

all: test benchmark lws_experiment

../dist/libgenome.a:
	$(MAKE) -C ..

test: ../dist/libgenome.a lw_greedy_test.c $(COMMON)
	$(CC) $(CFLAGS) lw_greedy_test.c $(COMMON) $(LDFLAGS) -o lw_greedy_test

benchmark: ../dist/libgenome.a lw_benchmark.c $(COMMON)
	$(CC) $(CFLAGS) lw_benchmark.c $(COMMON) $(LDFLAGS) -o lw_benchmark

lws_experiment: ../dist/libgenome.a lws_experiment.c $(LWS) lws_exact.h
	$(CC) $(CFLAGS) lws_experiment.c $(LWS) $(LDFLAGS) -o lws_experiment

run-test: test
	./lw_greedy_test

run-lws_experiment: lws_experiment
	./lws_experiment

clean:
	rm -f lw_greedy_test lw_benchmark lws_experiment

.PHONY: all test benchmark lws_experiment run-test run-lws_experiment clean
