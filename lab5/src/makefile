CC = gcc
CFLAGS = -Wall -Wextra -pthread

.PHONY: all clean

all: mutex_without mutex_with parallel_factorial deadlock

mutex_without: mutex.c
	$(CC) $(CFLAGS) -O0 -DUSE_MUTEX=0 -o $@ $<

mutex_with: mutex.c
	$(CC) $(CFLAGS) -O0 -DUSE_MUTEX=1 -o $@ $<

parallel_factorial: parallel_factorial.c
	$(CC) $(CFLAGS) -O2 -o $@ $<

deadlock: deadlock.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f mutex_without mutex_with parallel_factorial deadlock	