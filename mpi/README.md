# MPI track

Seven progressive studies of the MPI message-passing model, from the trivial ring to a full halo-exchange Poisson solver. Each subdirectory is self-contained: source, Makefile, original problem statement (`report.pdf`), and a short Markdown writeup.

| #  | Topic                                                                                       | Headline result                                                                                                                                  |
|----|---------------------------------------------------------------------------------------------|--------------------------------------------------------------------------------------------------------------------------------------------------|
| 01 | [Ring token passing](01-ring-token-passing/)                                                 | Round-trip latency for a single token through a ring of P processes; sequential by construction (no speedup expected, Amdahl's law walkthrough). |
| 02 | [Wallis product reduction (π estimation)](02-wallis-product-reduction/)                     | π via the Wallis infinite product; ≥ 95% parallel efficiency up to P = 4 on N = 3·10⁸ terms.                                                    |
| 03 | [Monte Carlo reduction (π estimation)](03-monte-carlo-pi-reduction/)                        | π via uniform sampling in the unit square; near-linear speedup on N = 5·10⁸ samples.                                                            |
| 04 | [Matrix add with derived datatypes](04-matrix-add-derived-datatypes/)                       | A negative-result study: speedup < 1 on a memory-bound `O(N²)` workload, even though the partition is embarrassingly parallel.                  |
| 05 | [Ping-pong send-mode benchmarks](05-pingpong-send-modes/)                                   | Bandwidth curves for `Send`, `Ssend`, `Bsend` and `Isend/Irecv` from 1 double to 80 KB; non-blocking peaks at ~27 GB/s on shared-memory MPI.    |
| 06 | [3D Cartesian topology and sub-communicators](06-cartesian-3d-topology/)                    | Constructing XY, YZ, XZ planes from a single 3D Cartesian communicator via `MPI_Cart_sub`, with rank reordering observable on each plane.        |
| 07 | [2D Poisson solver with halo exchange](07-poisson-2d-stencil/)                              | Jacobi iteration on a 500×500 grid converges in ~16k iterations; near-linear speedup up to P = 4, performance plateau on Apple M2 Pro at P = 8. |

## Build environment

Tested with:
- **Open MPI** 5.x on macOS (Homebrew, Apple M2 Pro)
- **MPICH** on Linux

All Makefiles use `mpicc -O2 -Wall -std=c99`.

## Running

```bash
cd 03-monte-carlo-pi-reduction
make
mpirun --oversubscribe -np 4 ./monte_carlo_mpi
```

Drop `--oversubscribe` on a real cluster.
