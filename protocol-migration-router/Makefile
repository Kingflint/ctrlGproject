CC = gcc
CFLAGS = -Wall -Wextra -g -O0
LIBS = -lcriterion

all: test

test_runner: test_solution.c solution.c
	$(CC) $(CFLAGS) test_solution.c solution.c -o test_runner $(LIBS)

test_runner_base: test_solution.c base.c
	$(CC) $(CFLAGS) test_solution.c base.c -o test_runner_base $(LIBS)

test: test_runner
	./test_runner

test-base: test_runner_base
	./test_runner_base || true

clean:
	rm -f *.o test_runner test_runner_base

.PHONY: all test test-base clean
