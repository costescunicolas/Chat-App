CC=g++
CFLAGS=-std=c++17 -Wall -Wextra

all: build

build: server subscriber

server: common.o server.o
	$(CC) $(CFLAGS) $^ -o $@

server.o: server.cpp common.h
	$(CC) $(CFLAGS) -c $<

subscriber: common.o subscriber.o
	$(CC) $(CFLAGS) $^ -o $@

subscriber.o: subscriber.cpp common.h
	$(CC) $(CFLAGS) -c $<

common.o: common.cpp common.h
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f *.o server subscriber
