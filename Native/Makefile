CC ?= cc
CXX ?= c++
CFLAGS ?= -O3 -march=native -flto -std=c11 -Wall -Wextra -pedantic
CXXFLAGS ?= -O3 -march=native -flto -std=c++20 -Wall -Wextra -pthread
LDFLAGS ?= -lm
CXXLDFLAGS ?= -lm -pthread -ldl

GAIDER_SRC := ../Third Party/gaider12eye/src
GAIDER_SG := $(GAIDER_SRC)/stronghold_generator

all: mcmacro portal_scan portal_scan_site

mcmacro: src/mcmacro.c
	$(CC) $(CFLAGS) $< $(LDFLAGS) -o $@

portal_scan: src/portal_scan.c
	$(CC) $(CFLAGS) $< $(LDFLAGS) -o $@

portal_scan_site: src/portal_scan_site.cpp
	$(CXX) $(CXXFLAGS) $< \
		"$(GAIDER_SRC)/lib.cpp" \
		"$(GAIDER_SG)/BoundingBox.cpp" \
		"$(GAIDER_SG)/Piece.cpp" \
		"$(GAIDER_SG)/PiecePlaceCount.cpp" \
		"$(GAIDER_SG)/PieceWeight.cpp" \
		"$(GAIDER_SG)/StrongholdGenerator.cpp" \
		"$(GAIDER_SG)/XrsrRandom.cpp" \
		$(CXXLDFLAGS) -o $@

run: mcmacro
	./mcmacro --seed 42 --replay replay.tsv

clean:
	rm -f mcmacro mcmacro.exe portal_scan portal_scan.exe portal_scan_site portal_scan_site.exe replay.tsv replay.jsonl

.PHONY: all run clean
