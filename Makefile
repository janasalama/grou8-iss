CC     ?= gcc
CFLAGS ?= -O2 -Wall -Wextra -Wno-unused-parameter
SRC    := $(wildcard src/*.c)

iss: $(SRC) src/iss.h
	$(CC) $(CFLAGS) -o $@ $(SRC)

clean:
	rm -f iss

.PHONY: clean

test: iss
	sh tests/run_own.sh

.PHONY: test
