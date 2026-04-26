# Wallis product reduction (π estimation)

**MPI primitives covered.** Block decomposition over a contiguous index range, `MPI_Reduce` with `MPI_PROD` to a single root, `MPI_Wtime` for wall-clock measurement.

**Problem.** Estimate π using the Wallis infinite product

```
π = 2 · ∏ (4n²) / (4n² − 1),   n = 1, 2, 3, …
```

Each factor is slightly greater than 1 and tends to 1 as n grows; the product converges to π/2. The task is to truncate the product at N terms, parallelise the computation across P processes, reduce the partial products to rank 0, and multiply the result by 2.

**Approach.** The index range `[1, N]` is split into P contiguous blocks. Each process computes the local product over its assigned indices in O(N/P) time. A single `MPI_Reduce(local_product, global_product, 1, MPI_DOUBLE, MPI_PROD, 0, MPI_COMM_WORLD)` collects the result on rank 0, which then prints `2 · global_product` as the π estimate. The sequential reference is a separate binary that uses `clock_gettime(CLOCK_MONOTONIC)` for fair comparison with the MPI run's `MPI_Wtime`.

**Headline result.** N = 3 × 10⁸, MacBook Pro M2 Pro, three runs averaged. Parallel efficiency stays above **95% up to P = 4**. The MPI runtime overhead is negligible at this problem size: T_MPI(P=1) is essentially equal to T_seq, confirming that the cost of `MPI_Init` and the single reduction is invisible against the O(N/P) compute.

**Build and run.**

```bash
make
./wallis_seq                                  # sequential reference
mpirun --oversubscribe -np 4 ./wallis_mpi     # parallel
```

**Files.**
- `wallis_seq.c` sequential reference.
- `wallis_mpi.c` MPI version with block decomposition and `MPI_Reduce`.
- `Makefile` build with `mpicc -O2 -Wall -std=c99`.
- `report.pdf` original problem statement and full writeup with the speedup table and figure.

**Acknowledgments.** Course of Prof. Karim Habib Omar Hasnaoui, M1 QDCS, Université Paris-Saclay (IJCLab).
