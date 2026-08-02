CC = gcc
CFLAGS = -O3 -fPIC -Wall -Wextra -std=c11 -I./src
LDFLAGS = -shared -lm

SRC = src/qubo_kernel.c
OBJ = bin/qubo_kernel.o
SO = bin/qubo_kernel.so

.PHONY: all clean test

all: $(SO)

$(SO): $(OBJ)
	$(CC) $(LDFLAGS) -o $@ $^

$(OBJ): $(SRC) src/qubo_kernel.h
	mkdir -p bin
	$(CC) $(CFLAGS) -c -o $@ $(SRC)

clean:
	rm -f bin/*.o bin/*.so

test: $(SO)
	@echo "Kernel built successfully. Size: $$(wc -c < $(SO)) bytes"
