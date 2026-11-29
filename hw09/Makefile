CC = cc
CFLAGS = -Wall -Wextra -g

all: ht.o

ht.o: ht.c ht.h
	$(CC) $(CFLAGS) -c ht.c

tests/test_ht.o: tests/test_ht.c ht.h
	$(CC) $(CFLAGS) -I. -c tests/test_ht.c -o tests/test_ht.o

tests/test_ht: tests/test_ht.o ht.o
	$(CC) $(CFLAGS) -o tests/test_ht tests/test_ht.o ht.o

test: tests/test_ht
	./tests/test_ht

memcheck:
	$(MAKE) clean
	$(MAKE) test CFLAGS="-Wall -Wextra -g -fsanitize=address,undefined -fno-omit-frame-pointer"
	$(MAKE) clean

leaks: tests/test_ht
	leaks --atExit -- ./tests/test_ht

clean:
	rm -rf *.o tests/*.o tests/test_ht tests/test_ht.dSYM

.PHONY: all test memcheck leaks clean
