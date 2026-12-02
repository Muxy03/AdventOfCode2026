CC = cc
CFLAGS = -Wall -Wextra -pedantic -std=c11

BINARIES = day1/main day2/main

.PHONY: all clean test

all: $(BINARIES)

day1/main: day1/main.c
	$(CC) $(CFLAGS) -o $@ $<

day2/main: day2/main.c
	$(CC) $(CFLAGS) -o $@ $<

test: all
	./day1/main day1/test.txt
	./day2/main day2/test.txt

clean:
	rm -f $(BINARIES)
