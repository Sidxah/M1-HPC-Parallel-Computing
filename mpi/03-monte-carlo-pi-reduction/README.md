# Monte Carlo π estimation with reduction

**MPI primitives covered.** `MPI_Bcast` to distribute the sample count, `MPI_Reduce` with `MPI_SUM` to gather partial counts, `MPI_Barrier` to sharpen wall-clock timing.

**Problem.** Estimate π by uniform Monte Carlo sampling in the unit square. Draw N points (x, y) ∈ [0, 1]², count those satisfying x² + y² ≤ 1, and compute π ≈ 4 · count / N. Rank 0 reads N from standard input, broadcasts it to every process, and the final count is collected through a reduction to rank 0.

**Approach.** Each rank seeds its own RNG with a rank-dependent seed (so that the points are not duplicated across processes), generates N/P samples, and counts how many fall inside the quarter-disk. A single `MPI_Reduce(local_count, global_count, 1, MPI_LONG, MPI_SUM, 0, MPI_COMM_WORLD)` gathers the result on rank 0. An `MPI_Barrier` is placed immediately before the timed region so that the measured time is the slowest worker, not the fastest.

**Headline result.** N = 5 × 10⁸, MacBook Pro M2 Pro. The workload is embarrassingly parallel: only two collective operations occur per run (one `MPI_Bcast` of 8 bytes, one `MPI_Reduce` of 8 bytes), both with O(log P) latency, against seconds of computation per worker. Speedup is near-linear up to the point where the M2 Pro's heterogeneous architecture (performance + efficiency cores) starts to dominate the timing.

A short discussion in the report addresses MPI runtime overhead: the difference between speedup measured against `T_seq` (the pure sequential binary) and against `T_MPI(P=1)` (the MPI binary on a single rank) isolates the cost of the MPI library itself.

**Build and run.**

```bash
make
echo 500000000 | mpirun --oversubscribe -np 4 ./monte_carlo_mpi
./monte_carlo_seq                              # sequential reference
```

**Files.**
- `monte_carlo_seq.c` sequential reference.
- `monte_carlo_mpi.c` MPI version with broadcast and reduction.
- `Makefile` build with `mpicc -O2 -Wall -std=c99`.
- `report.pdf` original problem statement and full writeup with speedup and efficiency curves.

**Acknowledgments.** Course of Prof. Karim Habib Omar Hasnaoui, M1 QDCS, Université Paris-Saclay (IJCLab).
