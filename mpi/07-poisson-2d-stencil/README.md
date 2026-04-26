# 2D Poisson solver with halo exchange

**MPI primitives covered.** 2D Cartesian decomposition (`MPI_Cart_create`, `MPI_Cart_coords`, `MPI_Cart_shift`), halo exchange with `MPI_Sendrecv` along both axes, derived datatypes (`MPI_Type_vector`) for non-contiguous column halos, convergence detection with `MPI_Allreduce(MPI_MAX)`, file output coordinated across ranks.

**Problem.** Solve the 2D Poisson equation on the unit square Ω = [0, 1] × [0, 1] with homogeneous Dirichlet boundary conditions:

```
∂²u/∂x² + ∂²u/∂y² = f(x, y),     u = 0 on ∂Ω
```

with `f(x, y) = 2 (x² − x + y² − y)`, whose exact solution is `u(x, y) = x y (x − 1)(y − 1)`. The domain is discretised on a regular `(ntx + 2) × (nty + 2)` grid with spacings `hx = 1/(ntx+1)` and `hy = 1/(nty+1)`, and solved by Jacobi iteration:

```
u_{i,j}^{n+1} = c0 [c1 (u_{i+1,j}^n + u_{i-1,j}^n) + c2 (u_{i,j+1}^n + u_{i,j-1}^n) − f_{i,j}]
```

with `c0 = h_x² h_y² / (2 (h_x² + h_y²))`, `c1 = 1 / h_x²`, `c2 = 1 / h_y²`. Iteration stops when `max_{i,j} |u^{n+1} - u^n| < ε = 2·10⁻¹⁶` or after 100 000 iterations, whichever comes first.

**Approach.** The grid is partitioned across a 2D process grid using `MPI_Cart_create`. Each process owns an interior block `[sx..ex] × [sy..ey]` with one ghost cell on each of its four boundaries. At every iteration, each rank exchanges its boundary rows and columns with its four Cartesian neighbours via four `MPI_Sendrecv` calls. The column halos are non-contiguous in the row-major C layout, so a derived `MPI_Type_vector(blocks_along_y, 1, stride_along_x, MPI_DOUBLE, &column_type)` is used to send and receive them as a single MPI message.

After updating, every rank computes its local maximum residual and combines them into a global maximum with `MPI_Allreduce(local_max, global_max, 1, MPI_DOUBLE, MPI_MAX, MPI_COMM_WORLD)`. The Allreduce (rather than Reduce + Bcast) is used because every rank needs the result to decide whether to continue.

The architecture is split across four files for clarity: `parallel.c`/`.h` builds the Cartesian topology and the column datatype, `compute.c`/`.h` runs the Jacobi update and the halo exchange, `exact_solution.c` implements the analytic reference for error reporting, `read.c` parses the configuration in `poisson.data`. The entry point `poisson.c` orchestrates the loop.

**Headline result.** A 500 × 500 grid converges in roughly 16 000 iterations (for the configured tolerance). On a MacBook Pro M2 Pro with Open MPI: **near-linear speedup up to P = 4**, then a clear performance drop at P = 8. The drop is consistent across runs and is attributed in the report to the M2 Pro's heterogeneous architecture (performance + efficiency cores) becoming the binding constraint once the parallel grid is small enough that per-rank work no longer hides the inter-core communication. Larger grids would push this break-even further to the right.

**Build and run.**

```bash
make
mpirun --oversubscribe -np 4 ./poisson
```

The grid size and convergence parameters are read from `poisson.data` at startup. Edit that file to change problem size.

**Files.**
- `poisson.c` entry point and main Jacobi loop.
- `parallel.c`, `parallel.h` Cartesian topology, neighbour discovery, column-halo datatype.
- `compute.c`, `compute.h` Jacobi update and halo exchange via `MPI_Sendrecv`.
- `exact_solution.c` analytic reference for error reporting.
- `read.c`, `params.h` configuration parsing.
- `poisson.data` runtime configuration (grid size, tolerance, max iterations).
- `Makefile` multi-file build with `mpicc -O2 -Wall -std=c99`.
- `report.pdf` original problem statement and full writeup, including the convergence table and the speedup/efficiency analysis.

**Acknowledgments.** Course of Prof. Karim Habib Omar Hasnaoui, M1 QDCS, Université Paris-Saclay (IJCLab). The exercise scaffold (split into `parallel`, `compute`, `read`, `exact_solution` modules) follows a teaching template by **Dimitri Lecas** (IDRIS, CNRS).
