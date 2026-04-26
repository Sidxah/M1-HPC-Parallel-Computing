# Problem 4: Matrix Addition/Subtraction
# Makefile for sequential and MPI (horizontal + vertical) versions

CC      = mpicc
CFLAGS  = -O2 -Wall -std=c99
LDFLAGS = -lm
SEQ_CC  = cc
NP      ?= 4
N       ?= 4000

TARGETS = mat_add_seq mat_add_horizontal mat_add_vertical

.PHONY: all clean run run_seq run_horizontal run_vertical verify

all: $(TARGETS)

mat_add_seq: mat_add_seq.c
	$(SEQ_CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

mat_add_horizontal: mat_add_horizontal.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

mat_add_vertical: mat_add_vertical.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

# Run sequential version
run_seq: mat_add_seq
	./mat_add_seq $(N)

# Run MPI horizontal slices
run_horizontal: mat_add_horizontal
	mpirun --oversubscribe -np $(NP) ./mat_add_horizontal $(N)

# Run MPI vertical slices
run_vertical: mat_add_vertical
	mpirun --oversubscribe -np $(NP) ./mat_add_vertical $(N)

# Run all versions
run: run_seq run_horizontal run_vertical

# Quick verification with small matrix
verify: $(TARGETS)
	@echo "=== Verification with N=8, NP=4 ==="
	@echo "--- Sequential ---"
	./mat_add_seq 8
	@echo ""
	@echo "--- Horizontal Slices (4 procs) ---"
	mpirun --oversubscribe -np 4 ./mat_add_horizontal 8
	@echo ""
	@echo "--- Vertical Slices (4 procs) ---"
	mpirun --oversubscribe -np 4 ./mat_add_vertical 8

clean:
	rm -f $(TARGETS) *.o benchmark_results.csv
