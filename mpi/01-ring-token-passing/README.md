# Ring token passing

**MPI primitives covered.** `MPI_Send`, `MPI_Recv`, `MPI_Wtime` for wall-clock timing, `MPI_Barrier` for synchronisation, `MPI_Abort` for error handling.

**Problem.** A token (an integer counter) circulates around a ring of P processes. Each process receives the token from its left neighbour, increments it, and forwards it to its right neighbour. The token is forwarded until its value reaches a final threshold V_f, at which point the ring stops.

**Approach.** The communication pattern is intentionally arranged so that not every process posts `MPI_Recv` simultaneously, which would deadlock; rank 0 starts by sending into the ring and only then begins receiving, while every other rank receives first and then sends. Termination is decided locally by each rank when it sees a token value that has reached the threshold; the rank that observes termination forwards one last token so the ring drains cleanly.

**Headline observation.** This is a fundamentally sequential algorithm: at any given time only one process is active while the others block on `MPI_Recv`. There is no speedup to measure here. The exercise is a controlled illustration of Amdahl's law on the extreme end of the spectrum (the parallel fraction is zero), and an introduction to the deadlock-avoidance discipline that the rest of the course builds on. The measured token-pass latency on shared-memory MPI is on the order of a few microseconds per hop.

**Build and run.**

```bash
make
mpirun --oversubscribe -np 4 ./ring
```

**Files.**
- `ring.c` source.
- `Makefile` build with `mpicc -O2 -Wall -std=c99`.
- `report.pdf` original problem statement and full writeup with results.

**Acknowledgments.** Course of Prof. Karim Habib Omar Hasnaoui, M1 QDCS, Université Paris-Saclay (IJCLab).
