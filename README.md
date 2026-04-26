# M1 HPC and Parallel Computing

Implementations and short scaling studies of parallel and distributed algorithms in **MPI**, **OpenMP** and **C++**, written by Sid Ahmed Bouamama during the M1 in Quantum & Distributed Computer Science (QDCS) at Université Paris-Saclay. Each problem is paired with a self-contained Markdown writeup so the repository doubles as a personal reference for parallel-systems intuition.

The work is drawn from the *MPI Programming* course of **Prof. Karim Habib Omar Hasnaoui** (Laboratoire de physique des deux infinis Irène Joliot-Curie, IJCLab, Paris-Saclay), with one exercise scaffold from **Dimitri Lecas** (IDRIS, CNRS) on the parallel Poisson solver.

## Why MPI for an AI candidate

Modern foundation models live on parallel hardware. Distributed training, tensor parallelism, FSDP, expert parallelism, async reductions: none of these are sensible without a working mental model of message passing, of strong-versus-weak scaling, of where the communication bottleneck actually lives. Doing the basics in MPI by hand is how that intuition becomes load-bearing rather than performative.

The same is true on the inference side. Efficient serving (vLLM, TGI, DeepSpeed-Inference) is fundamentally a parallel-systems problem, and being comfortable thinking about ranks, communicators and collective operations is non-negotiable. The MPI primitives in this repository (point-to-point, collectives, Cartesian topologies, halo exchange, derived datatypes) are the same primitives that show up in modern DL infrastructure, just at a smaller and more inspectable scale.

## Repository map

| #  | Topic                                                                                                | Primitives demonstrated                                                                                  |
|----|------------------------------------------------------------------------------------------------------|----------------------------------------------------------------------------------------------------------|
| 01 | [Ring token passing](mpi/01-ring-token-passing/)                                                      | `MPI_Send` / `MPI_Recv`, deadlock-avoidance pattern, ring topology                                       |
| 02 | [Wallis product reduction (π estimation)](mpi/02-wallis-product-reduction/)                          | `MPI_Reduce` with `MPI_PROD`, block decomposition, embarrassingly parallel reduction                     |
| 03 | [Monte Carlo reduction (π estimation)](mpi/03-monte-carlo-pi-reduction/)                              | `MPI_Bcast`, `MPI_Reduce` with `MPI_SUM`, `MPI_Barrier` for clean timing                                 |
| 04 | [Matrix addition with derived datatypes](mpi/04-matrix-add-derived-datatypes/)                       | `MPI_Type_vector`, `MPI_Type_create_resized`, `MPI_Scatter`/`MPI_Gather` with column and row slicing     |
| 05 | [Ping-pong: four send-mode benchmarks](mpi/05-pingpong-send-modes/)                                   | Standard `MPI_Send`, `MPI_Ssend`, `MPI_Bsend` with `MPI_Buffer_attach`, non-blocking `MPI_Isend`/`Irecv` |
| 06 | [3D Cartesian topology and sub-communicators](mpi/06-cartesian-3d-topology/)                          | `MPI_Cart_create`, `MPI_Cart_sub`, sub-communicator collectives                                          |
| 07 | [2D Poisson solver with halo exchange](mpi/07-poisson-2d-stencil/)                                    | Jacobi iteration, `MPI_Sendrecv` for halo exchange, `MPI_Allreduce` for convergence detection            |

Each subdirectory contains the C source(s), a `Makefile`, the original PDF report, and a `README.md` summarising the problem, the approach, the key MPI calls, and the headline result.

## Build and run

All seven problems require a standard MPI installation. The code was developed and tested with **Open MPI** on macOS (Homebrew) and **MPICH** on Linux. The Makefiles target `mpicc -O2 -Wall -std=c99`.

```bash
# Pick a problem
cd mpi/03-monte-carlo-pi-reduction

# Compile
make

# Run with 4 processes
mpirun --oversubscribe -np 4 ./monte_carlo_mpi
```

The `--oversubscribe` flag is needed when running more MPI ranks than physical cores on a laptop. On a real cluster, drop it.

## Status

The MPI track (problems 01 through 07) is the first push. The OpenMP track (`openmp/`) and the distributed-algorithms theory track (`distributed-algorithms/`) are folder-stubbed and will be added as the corresponding M1 coursework is cleaned up.

## Acknowledgments

- **Prof. Karim Habib Omar Hasnaoui** (IJCLab, Paris-Saclay) for the *MPI Programming* course of the M1 QDCS, and for the problem statements of all seven exercises.
- **Dimitri Lecas** (IDRIS, CNRS) for the scaffold of the Poisson solver exercise (problem 07).

The original problem statements (course-provided) are bundled in each subdirectory as `report.pdf` for transparency; the writeups, code, results and discussion in those PDFs are the author's own work.

## License

[MIT](LICENSE).
