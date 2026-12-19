CC ?= cc
CFLAGS ?= -O3 -march=native -flto -std=c11 -Wall -Wextra -pedantic
LDFLAGS ?= -lm

all: mcmacro portal_scan

mcmacro: src/mcmacro.c
	$(CC) $(CFLAGS) $< $(LDFLAGS) -o $@

portal_scan: src/portal_scan.c
	$(CC) $(CFLAGS) $< $(LDFLAGS) -o $@

run: mcmacro
	./mcmacro --seed 42 --replay replay.tsv

clean:
	rm -f mcmacro mcmacro.exe portal_scan portal_scan.exe replay.tsv

.PHONY: all run clean
