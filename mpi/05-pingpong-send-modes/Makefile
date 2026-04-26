# Makefile for Problem 5: Ping-pong and communication modes
# Course: MPI Parallel Computing, Paris-Saclay / IJCLab

CC       = mpicc
CFLAGS   = -O2 -Wall -std=c99
LDFLAGS  =
NP       ?= 2

BINS = ping_pong_standard ping_pong_synchronous ping_pong_buffered ping_pong_nonblocking

.PHONY: all clean run_all run_standard run_synchronous run_buffered run_nonblocking

all: $(BINS)

ping_pong_standard:     ping_pong_standard.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

ping_pong_synchronous:  ping_pong_synchronous.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

ping_pong_buffered:     ping_pong_buffered.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

ping_pong_nonblocking:  ping_pong_nonblocking.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

run_all: $(BINS) run_standard run_synchronous run_buffered run_nonblocking

run_standard: ping_pong_standard
	@echo "=== Standard mode ==="
	mpirun --oversubscribe -np $(NP) ./ping_pong_standard

run_synchronous: ping_pong_synchronous
	@echo "=== Synchronous mode ==="
	mpirun --oversubscribe -np $(NP) ./ping_pong_synchronous

run_buffered: ping_pong_buffered
	@echo "=== Buffered mode ==="
	mpirun --oversubscribe -np $(NP) ./ping_pong_buffered

run_nonblocking: ping_pong_nonblocking
	@echo "=== Non-blocking mode ==="
	mpirun --oversubscribe -np $(NP) ./ping_pong_nonblocking

clean:
	rm -f $(BINS) *.o
