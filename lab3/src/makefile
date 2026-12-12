CC=gcc
CFLAGS=-I.

.PHONY: all clean

all: sequential_min_max parallel_min_max run_sequential

sequential_min_max: sequential_min_max.c utils.o find_min_max.o
	$(CC) $(CFLAGS) -o $@ $^

parallel_min_max: parallel_min_max.c utils.o find_min_max.o
	$(CC) $(CFLAGS) -o $@ $^

utils.o: utils.c utils.h
	$(CC) $(CFLAGS) -c utils.c -o utils.o

find_min_max.o: find_min_max.c find_min_max.h utils.h
	$(CC) $(CFLAGS) -c find_min_max.c -o find_min_max.o

run_sequential: run_sequential.c sequential_min_max
	$(CC) $(CFLAGS) -o run_sequential run_sequential.c

clean:
	rm -f utils.o find_min_max.o sequential_min_max parallel_min_max run_sequential