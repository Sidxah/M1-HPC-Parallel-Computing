# OpenMP track

This folder is a placeholder for the OpenMP track of the umbrella repository. Coursework from the M1 QDCS *Parallel Programming with OpenMP* sessions (scheduling strategies, reductions, atomics, tasks, hybrid MPI + OpenMP) will be cleaned up and added here.

Topics that will be covered when the track is pushed:

- `#pragma omp parallel for` with `static`, `dynamic` and `guided` scheduling, and the impact on load imbalance.
- `reduction`, `atomic`, `critical` and the cost hierarchy between them.
- `task` and `taskloop` for irregular workloads (recursion, graph traversal).
- Hybrid MPI + OpenMP combining process-level and thread-level parallelism on a single node, with a comparative scaling study against the pure-MPI baselines in `../mpi/`.
