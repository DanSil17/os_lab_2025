CC = gcc
CFLAGS = -Wall -Wextra -O2

.PHONY: all clean

all: parallel_min_max process_memory zombie psum

parallel_min_max: parallel_min_max.c find_min_max.o utils.o
	$(CC) $(CFLAGS) -o $@ $^

process_memory: process_memory.c
	$(CC) $(CFLAGS) -o $@ $<

zombie: zombie.c
	$(CC) $(CFLAGS) -o $@ $<

utils.o: utils.c utils.h
	$(CC) $(CFLAGS) -c $< -o $@

find_min_max.o: find_min_max.c find_min_max.h utils.h
	$(CC) $(CFLAGS) -c $< -o $@

sum.o: sum.c sum.h
	$(CC) $(CFLAGS) -c $< -o $@

libsum.a: sum.o
	ar rcs $@ $^

psum: parallel_sum.c sum.h utils.o libsum.a
	$(CC) $(CFLAGS) -pthread -o $@ parallel_sum.c utils.o -L. -lsum

clean:
	rm -f *.o libsum.a parallel_min_max process_memory zombie psum