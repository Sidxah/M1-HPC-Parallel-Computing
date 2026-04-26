# Matrix addition with derived datatypes

**MPI primitives covered.** Derived datatypes via `MPI_Type_vector` and `MPI_Type_create_resized` to describe non-contiguous slices of a row-major matrix, `MPI_Scatter` and `MPI_Gather`, two complementary partitioning strategies (row blocks and column blocks).

**Problem.** Compute C = A + B and D = A − B for two N × N matrices, parallelised across P processes. The exercise compares two natural data partitions:
- **Horizontal slices**: each process owns a contiguous block of N/P rows. Communication is contiguous in memory.
- **Vertical slices**: each process owns a contiguous block of N/P columns. Communication is non-contiguous in row-major C and requires a derived datatype to express the column slice as a single MPI message.

**Approach.** The horizontal version is straightforward: rank 0 holds A and B in row-major order, scatters N/P contiguous rows to each rank, every rank computes its local C and D, and a gather collects the results. The vertical version constructs an `MPI_Type_vector` of count N, blocklength N/P, stride N (one column slice), then `MPI_Type_create_resized` so the extent matches the column-block size. This lets `MPI_Scatter` and `MPI_Gather` move column blocks with a single call, which is the textbook idiom for non-contiguous data movement in MPI.

**Headline result.** A negative-result study, kept honest in the report. On the test machine (MacBook Pro M2 Pro, shared-memory MPI), **all measured speedups are below 1**, even though the partition is embarrassingly parallel. The reason is that the per-element compute is a single floating-point add, an `O(N²)` workload, while the data has to be scattered (`O(N²)` communication) and gathered (`O(N²)` again) before and after. With memory bandwidth (not flops) as the binding constraint, parallelisation makes the problem slower, not faster. The exercise is precisely the kind of result that builds intuition for when MPI is the wrong tool: low arithmetic intensity workloads dominated by data movement.

**Build and run.**

```bash
make
./mat_add_seq                                          # sequential reference
mpirun --oversubscribe -np 4 ./mat_add_horizontal      # row partition
mpirun --oversubscribe -np 4 ./mat_add_vertical        # column partition (derived datatype)
```

**Files.**
- `mat_add_seq.c` sequential reference.
- `mat_add_horizontal.c` MPI version with row partition.
- `mat_add_vertical.c` MPI version with column partition and `MPI_Type_vector`.
- `Makefile` build with `mpicc -O2 -Wall -std=c99`.
- `report.pdf` original problem statement and full writeup with the (sub-1) speedup analysis.

**Acknowledgments.** Course of Prof. Karim Habib Omar Hasnaoui, M1 QDCS, Université Paris-Saclay (IJCLab).
