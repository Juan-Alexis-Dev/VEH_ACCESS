# Pruebas en la PC (sin placa). Uso: cd Tests && make
CC     = gcc
CFLAGS = -Wall -Wextra -std=c11 -DVEH_PC_TEST -Istubs -I../Common -I../Access -I../Barrier -I../Interface
CLOCK_TEST = -DCLOCK_START_HOUR=6 -DCLOCK_START_MINUTE=58 -DCLOCK_SPEED=60
SYSTEM_SRC = ../Access/access.c ../Access/lockout.c ../Access/hour_source.c ../Barrier/barrier.c \
             ../Barrier/presence.c ../Interface/buttons.c ../Interface/indicators.c \
             ../Interface/terminal.c stubs/hal_stub.c

all: test_access test_card test_clock test_clock_pot test_system
	./test_access
	./test_card
	./test_clock
	./test_clock_pot
	./test_system

test_access: test_access.c ../Access/access.c ../Access/lockout.c ../Access/hour_source.c stubs/hal_stub.c
	$(CC) $(CFLAGS) $^ -o $@

test_card: test_card.c ../Barrier/card_format.c
	$(CC) $(CFLAGS) $^ -o $@

test_clock: test_clock.c ../Access/hour_source.c stubs/hal_stub.c
	$(CC) $(CFLAGS) $(CLOCK_TEST) -DCLOCK_USE_POT=0 $^ -o $@

test_clock_pot: test_clock.c ../Access/hour_source.c stubs/hal_stub.c
	$(CC) $(CFLAGS) $(CLOCK_TEST) -DCLOCK_USE_POT=1 $^ -o $@

test_system: test_system.c $(SYSTEM_SRC)
	$(CC) $(CFLAGS) -DCLOCK_SPEED=1 $^ -o $@

clean:
	rm -f test_access test_card test_clock test_clock_pot test_system

.PHONY: all clean
