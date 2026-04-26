# 3D Cartesian topology and sub-communicators

**MPI primitives covered.** `MPI_Cart_create` (build a 3D Cartesian communicator with periodicity per axis), `MPI_Cart_coords` (translate ranks to grid coordinates), `MPI_Cart_shift` (find neighbours along a given axis), `MPI_Cart_sub` (factor a 3D Cartesian communicator into 2D planes), collective operations on the resulting sub-communicators.

**Problem.** Build a 3D Cartesian communicator over a P-process grid (the test uses `dims = MPI_Dims_create(P, 3, dims)` to get a balanced shape), then split it into 2D sub-communicators along each pair of axes (XY-planes, YZ-planes, XZ-planes) using `MPI_Cart_sub`. For each sub-communicator, perform a small collective (a per-plane sum or rank gather) to demonstrate that the sub-communicator is correctly constructed and isolates communication to the chosen plane.

**Approach.** The parent 3D communicator is created with `reorder = 1` so the MPI runtime is free to renumber ranks for locality. For each sub-axis triple, the program calls `MPI_Cart_sub(parent_comm, remain_dims, &sub_comm)` with `remain_dims = {1, 1, 0}` to keep XY (drop Z), `{0, 1, 1}` to keep YZ (drop X), `{1, 0, 1}` to keep XZ (drop Y). The key property is that **the resulting sub-communicators retain their Cartesian structure**: subsequent calls to `MPI_Cart_coords` or `MPI_Cart_shift` work on the sub-communicator without re-creation. This is the operational difference between `MPI_Cart_sub` and `MPI_Comm_split`: the latter returns a generic communicator that no longer knows it is part of a grid.

To get clean ordered output (so a human can verify which rank ended up in which plane), the program uses a sequence of `MPI_Barrier` calls between rank prints. This is O(P) in latency and only acceptable for diagnostic output, but it makes the result deterministic.

**Headline observation.** The exercise is mostly about the API contract: what `MPI_Cart_sub` actually preserves (Cartesian metadata, periodicity per retained dimension) and what is lost (the dimensions you projected out). The result is the kind of machinery you reuse without thinking about it the moment you start writing a stencil solver on a 2D or 3D grid (see problem 07 for the 2D case in action).

**Build and run.**

```bash
make
mpirun --oversubscribe -np 8 ./cartesian3d
```

The program assumes `P` factors well into a roughly cubic 3D grid (P = 8 gives a 2×2×2 grid, which is the cleanest test). For other P, `MPI_Dims_create` will pick something reasonable.

**Files.**
- `cartesian3d.c` source.
- `Makefile` build with `mpicc -O2 -Wall -std=c99`.
- `report.pdf` original problem statement and full writeup.

**Acknowledgments.** Course of Prof. Karim Habib Omar Hasnaoui, M1 QDCS, Université Paris-Saclay (IJCLab).
