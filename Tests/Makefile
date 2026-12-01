# Pruebas en la PC (sin placa). Uso: cd Tests && make
CC     = gcc
CFLAGS = -Wall -Wextra -std=c11 -DVEH_PC_TEST -Istubs -I../Common -I../Access -I../Barrier -I../Interface

all: test_access test_card test_system
	./test_access
	./test_card
	./test_system

test_access: test_access.c ../Access/access.c ../Access/lockout.c stubs/hal_stub.c
	$(CC) $(CFLAGS) $^ -o $@

test_card: test_card.c ../Barrier/card_format.c
	$(CC) $(CFLAGS) $^ -o $@

test_system: test_system.c ../Access/access.c ../Access/lockout.c ../Barrier/barrier.c \
             ../Barrier/presence.c ../Interface/buttons.c ../Interface/indicators.c \
             ../Interface/terminal.c stubs/hal_stub.c
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f test_access test_card test_system

.PHONY: all clean
