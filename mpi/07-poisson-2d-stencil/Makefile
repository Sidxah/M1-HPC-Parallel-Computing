# Makefile for Problem 7 - Poisson Equation Solver
# MPI Parallel Computing - Paris-Saclay / IJCLab

MPICC   = mpicc
CC      = gcc
CFLAGS  = -g -O2 -Wall -std=c99
LDFLAGS = -lm

NP ?= 4
MPIFLAGS = --oversubscribe

POISSON_SRC = poisson.c parallel.c compute.c
POISSON_HDR = parallel.h compute.h params.h
POISSON_OBJ = $(POISSON_SRC:.c=.o)

.PHONY: all clean run verify

all: poisson read_data exact_solution

poisson: $(POISSON_OBJ)
	$(MPICC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

poisson.o: poisson.c $(POISSON_HDR)
	$(MPICC) $(CFLAGS) -c -o $@ $<

parallel.o: parallel.c $(POISSON_HDR)
	$(MPICC) $(CFLAGS) -c -o $@ $<

compute.o: compute.c compute.h params.h
	$(MPICC) $(CFLAGS) -c -o $@ $<

read_data: read.c
	$(MPICC) $(CFLAGS) -o $@ $< $(LDFLAGS)

exact_solution: exact_solution.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

run: poisson
	@rm -f data.dat
	mpirun $(MPIFLAGS) -np $(NP) ./poisson

verify: poisson read_data exact_solution
	@rm -f data.dat fort.11
	mpirun $(MPIFLAGS) -np $(NP) ./poisson
	@echo "--- Reading data.dat ---"
	mpirun -np 1 ./read_data
	@echo "--- Verifying against exact solution ---"
	./exact_solution

clean:
	rm -f poisson read_data exact_solution
	rm -f $(POISSON_OBJ)
	rm -f data.dat fort.11
