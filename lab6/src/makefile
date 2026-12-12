CC = gcc
CFLAGS = -Wall -Wextra -O2 -pthread

.PHONY: all clean

all: client server

common.o: common.c common.h
	$(CC) $(CFLAGS) -c common.c -o common.o

libcommon.a: common.o
	ar rcs $@ $^

client: client.c common.h libcommon.a
	$(CC) $(CFLAGS) -o $@ client.c -L. -lcommon

server: server.c common.h libcommon.a
	$(CC) $(CFLAGS) -o $@ server.c -L. -lcommon

clean:
	rm -f client server common.o libcommon.a