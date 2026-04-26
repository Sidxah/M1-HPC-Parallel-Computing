# Makefile for Problem 2: π evaluation with Wallis formula
# Course: MPI Parallel Computing, Paris-Saclay / IJCLab

CC       = mpicc
CFLAGS   = -O2 -Wall -std=c99
LDFLAGS  = -lm
NP       ?= 4
N        ?= 300000000

# Targets
SEQ_BIN  = wallis_seq
MPI_BIN  = wallis_mpi

.PHONY: all clean run run_seq run_mpi benchmark

all: $(SEQ_BIN) $(MPI_BIN)

$(SEQ_BIN): wallis_seq.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

$(MPI_BIN): wallis_mpi.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

run: run_seq run_mpi

run_seq: $(SEQ_BIN)
	@echo "=== Sequential (N=$(N)) ==="
	./$(SEQ_BIN) $(N)

run_mpi: $(MPI_BIN)
	@echo "=== MPI with $(NP) processes (N=$(N)) ==="
	mpirun --oversubscribe -np $(NP) ./$(MPI_BIN) $(N)

benchmark: all
	@echo "Running full benchmark..."
	bash benchmark.sh

clean:
	rm -f $(SEQ_BIN) $(MPI_BIN) *.o
	rm -f benchmark_results.csv speedup.pdf
