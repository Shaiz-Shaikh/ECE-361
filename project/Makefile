CC = gcc
CFLAGS = -std=c11 -Wall -Wextra
OBJS = main.o sensor.o panel.o scenario.o bits.o fsm.o store.o aux.o report.o iom361_r4.o

all: weather

weather: $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o weather -lm

main.o: main.c aux.h fsm.h iom361_r4.h panel.h scenario.h sensor.h store.h
	$(CC) $(CFLAGS) -c main.c -o main.o

sensor.o: sensor.c sensor.h iom361_r4.h
	$(CC) $(CFLAGS) -c sensor.c -o sensor.o

panel.o: panel.c panel.h iom361_r4.h
	$(CC) $(CFLAGS) -c panel.c -o panel.o

scenario.o: scenario.c scenario.h
	$(CC) $(CFLAGS) -c scenario.c -o scenario.o

bits.o: bits.c bits.h
	$(CC) $(CFLAGS) -c bits.c -o bits.o

fsm.o: fsm.c fsm.h bits.h
	$(CC) $(CFLAGS) -c fsm.c -o fsm.o

store.o: store.c store.h sensor.h
	$(CC) $(CFLAGS) -c store.c -o store.o

aux.o: aux.c aux.h sensor.h
	$(CC) $(CFLAGS) -c aux.c -o aux.o

report.o: report.c report.h store.h sensor.h
	$(CC) $(CFLAGS) -c report.c -o report.o

iom361_r4.o: iom361_r4.c iom361_r4.h
	$(CC) $(CFLAGS) -c iom361_r4.c -o iom361_r4.o

tests/test_aux.o: tests/test_aux.c aux.h sensor.h
	$(CC) $(CFLAGS) -c tests/test_aux.c -o tests/test_aux.o

tests/test_aux: tests/test_aux.o aux.o
	$(CC) $(CFLAGS) tests/test_aux.o aux.o -o tests/test_aux

tests/test_store.o: tests/test_store.c store.h sensor.h
	$(CC) $(CFLAGS) -I. -c tests/test_store.c -o tests/test_store.o

tests/test_store: tests/test_store.o store.o
	$(CC) $(CFLAGS) tests/test_store.o store.o -o tests/test_store -lm

tests/test_report.o: tests/test_report.c report.h store.h sensor.h
	$(CC) $(CFLAGS) -I. -c tests/test_report.c -o tests/test_report.o

tests/test_report: tests/test_report.o report.o store.o
	$(CC) $(CFLAGS) tests/test_report.o report.o store.o -o tests/test_report -lm

test: tests/test_aux tests/test_store tests/test_report
	@checks=0; failed=0; bad=0; \
	for t in aux store report; do \
	    ./tests/test_$$t > tests/$$t.out || bad=1; \
	    cat tests/$$t.out; \
	    c=$$(tail -n 1 tests/$$t.out | awk '{print $$1}'); \
	    f=$$(tail -n 1 tests/$$t.out | awk '{print $$3}'); \
	    checks=$$((checks + c)); failed=$$((failed + f)); \
	done; \
	echo "TOTAL: $$checks checks, $$failed failed"; \
	[ $$failed -eq 0 ] && [ $$bad -eq 0 ]

memcheck:
	$(MAKE) clean
	$(MAKE) test CFLAGS="-std=c11 -Wall -Wextra -g -fsanitize=address,undefined -fno-omit-frame-pointer"
	$(MAKE) clean

clean:
	rm -f $(OBJS) weather tests/*.o tests/test_aux tests/test_store tests/test_report tests/*.out

.PHONY: all clean test memcheck
