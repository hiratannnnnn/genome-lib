CC       = gcc
CFLAGS   = -Wall -Wextra -Werror -std=c99 -I../includes -I.
LDFLAGS  = -L../dist -lgenome -lm

COMMON   = lw_greedy.c
LWS      = lws_exact.c

all: test benchmark lws_experiment lws_phase2

../dist/libgenome.a:
	$(MAKE) -C ..

test: ../dist/libgenome.a lw_greedy_test.c $(COMMON)
	$(CC) $(CFLAGS) lw_greedy_test.c $(COMMON) $(LDFLAGS) -o lw_greedy_test

benchmark: ../dist/libgenome.a lw_benchmark.c $(COMMON)
	$(CC) $(CFLAGS) lw_benchmark.c $(COMMON) $(LDFLAGS) -o lw_benchmark

lws_experiment: ../dist/libgenome.a lws_experiment.c $(LWS) lws_exact.h
	$(CC) $(CFLAGS) lws_experiment.c $(LWS) $(LDFLAGS) -o lws_experiment

lws_phase2: ../dist/libgenome.a lws_phase2.c $(LWS) lws_exact.h
	$(CC) $(CFLAGS) lws_phase2.c $(LWS) $(LDFLAGS) -o lws_phase2

run-test: test
	./lw_greedy_test

run-lws_experiment: lws_experiment
	./lws_experiment

run-lws_phase2: lws_phase2
	./lws_phase2

clean:
	rm -f lw_greedy_test lw_benchmark lws_experiment lws_phase2

.PHONY: all test benchmark lws_experiment lws_phase2 run-test \
	run-lws_experiment run-lws_phase2 clean
