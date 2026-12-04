CC = gcc
CFLAGS = -std=c11 -Wall -Wextra
OBJS = main.o sensor.o panel.o scenario.o bits.o fsm.o store.o aux.o report.o stamp.o iom361_r4.o

all: weather

weather: $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o weather -lm

main.o: main.c aux.h fsm.h iom361_r4.h panel.h report.h scenario.h sensor.h stamp.h store.h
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

stamp.o: stamp.c stamp.h
	$(CC) $(CFLAGS) -c stamp.c -o stamp.o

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

tests/test_status.o: tests/test_status.c fsm.h bits.h
	$(CC) $(CFLAGS) -I. -c tests/test_status.c -o tests/test_status.o

tests/test_status: tests/test_status.o fsm.o bits.o
	$(CC) $(CFLAGS) tests/test_status.o fsm.o bits.o -o tests/test_status

tests/test_stamp.o: tests/test_stamp.c stamp.h
	$(CC) $(CFLAGS) -I. -c tests/test_stamp.c -o tests/test_stamp.o

tests/test_stamp: tests/test_stamp.o stamp.o
	$(CC) $(CFLAGS) tests/test_stamp.o stamp.o -o tests/test_stamp

tests/test_sensor.o: tests/test_sensor.c sensor.h iom361_r4.h
	$(CC) $(CFLAGS) -I. -c tests/test_sensor.c -o tests/test_sensor.o

tests/test_sensor: tests/test_sensor.o sensor.o iom361_r4.o
	$(CC) $(CFLAGS) tests/test_sensor.o sensor.o iom361_r4.o -o tests/test_sensor -lm

test: weather tests/test_aux tests/test_store tests/test_report tests/test_status tests/test_stamp tests/test_sensor
	@checks=0; failed=0; bad=0; \
	for t in aux store report status stamp sensor; do \
	    ./tests/test_$$t > tests/$$t.out || bad=1; \
	    cat tests/$$t.out; \
	    c=$$(tail -n 1 tests/$$t.out | awk '{print $$1}'); \
	    f=$$(tail -n 1 tests/$$t.out | awk '{print $$3}'); \
	    checks=$$((checks + c)); failed=$$((failed + f)); \
	done; \
	for e in scenarios/*.expected; do \
	    sc=$${e%.expected}; \
	    opt=; \
	    [ $$sc = scenarios/report ] && opt=--report; \
	    checks=$$((checks + 1)); \
	    if ./weather $$sc.txt $$opt | diff - $$e > /dev/null; then \
	        echo "PASS scenario $$sc"; \
	    else \
	        echo "FAIL scenario $$sc"; failed=$$((failed + 1)); \
	    fi; \
	done; \
	echo "TOTAL: $$checks checks, $$failed failed"; \
	[ $$failed -eq 0 ] && [ $$bad -eq 0 ]

memcheck:
	$(MAKE) clean
	$(MAKE) test CFLAGS="-std=c11 -Wall -Wextra -g -fsanitize=address,undefined -fno-omit-frame-pointer"
	$(MAKE) clean

clean:
	rm -f $(OBJS) weather tests/*.o tests/test_aux tests/test_store tests/test_report tests/test_status tests/test_stamp tests/test_sensor tests/*.out

.PHONY: all clean test memcheck
