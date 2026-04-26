# Makefile for Problem 3: Monte Carlo π estimation
# Course: MPI Parallel Computing, Paris-Saclay / IJCLab
#
# Usage:
#   make   : build both sequential and MPI versions
#   make run   : run MPI version with NP processes (default NP=4)
#   make run_seq   : run sequential version
#   make benchmark : run full benchmark and generate speedup plot
#   make clean   : remove binaries and generated files

CC       = mpicc
CC_SEQ   = gcc
CFLAGS   = -O2 -Wall -std=c99
LDFLAGS  = -lm

NP       ?= 4
N        ?= 100000000

# Executables
SEQ_BIN  = monte_carlo_seq
MPI_BIN  = monte_carlo_mpi

.PHONY: all clean run run_seq benchmark

all: $(SEQ_BIN) $(MPI_BIN)

$(SEQ_BIN): monte_carlo_seq.c
	$(CC_SEQ) $(CFLAGS) -o $@ $< $(LDFLAGS)

$(MPI_BIN): monte_carlo_mpi.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

run: $(MPI_BIN)
	mpirun --oversubscribe -np $(NP) ./$(MPI_BIN) $(N)

run_seq: $(SEQ_BIN)
	./$(SEQ_BIN) $(N)

benchmark: all
	bash benchmark.sh

clean:
	rm -f $(SEQ_BIN) $(MPI_BIN)
	rm -f benchmark_results.csv speedup_plot.pdf
