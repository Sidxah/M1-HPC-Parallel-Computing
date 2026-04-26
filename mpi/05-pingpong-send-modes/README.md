# Ping-pong: four send-mode benchmarks

**MPI primitives covered.** `MPI_Send` (standard mode), `MPI_Ssend` (synchronous), `MPI_Bsend` with `MPI_Buffer_attach` (buffered), `MPI_Isend` and `MPI_Irecv` (non-blocking) followed by `MPI_Waitall`. Bandwidth and latency measurement with `MPI_Wtime`.

**Problem.** Implement the ping-pong benchmark in four flavours, one per MPI send mode, and compare their bandwidth and latency curves across a range of message sizes from a single double up to ~80 KB. Two ranks (P0 and P1) exchange messages back and forth; P0 measures the round-trip time. The goal is to understand operationally what each send mode actually does, and where the cost differences come from.

**Approach.** Each binary follows the same skeleton: warm-up phase (5 untimed round-trips so the MPI runtime can settle its internal buffers and caches), then a measurement phase of 10 timed round-trips, averaged. P0 always sends first, P1 always receives first; this avoids the worst-case `Ssend` deadlock where two processes both block on a synchronous send waiting for the partner's matching receive. The buffered-mode binary attaches an `MPI_Buffer_attach` of conservative size (a few MB). The non-blocking binary posts both `MPI_Irecv` and `MPI_Isend` simultaneously on each rank, then waits with `MPI_Waitall`.

**Headline result.** Three regimes are visible in the bandwidth curve. At very small message sizes (1 to a few doubles), the **non-blocking mode is fastest** (≈ 80 MB/s for a single double, against 53 MB/s for standard and 27 MB/s for synchronous); posting the receive simultaneously with the send removes one full round-trip of synchronisation. At medium sizes (kilobyte range), the standard mode catches up. At large sizes (≈ 80 KB), the bandwidth converges to about **27 GB/s for all four modes** on shared-memory MPI: standard reaches 27 098 MB/s, synchronous 26 790 MB/s, non-blocking sits in the same range. This convergence at large sizes is consistent with the picture that send-mode differences are essentially synchronisation overhead, which becomes negligible against the bandwidth of bulk data movement.

**Build and run.**

```bash
make
mpirun --oversubscribe -np 2 ./ping_pong_standard
mpirun --oversubscribe -np 2 ./ping_pong_synchronous
mpirun --oversubscribe -np 2 ./ping_pong_buffered
mpirun --oversubscribe -np 2 ./ping_pong_nonblocking
```

Each binary writes a CSV-friendly table to standard output (message size, time per round-trip, one-way bandwidth) so the four runs can be combined into a single comparison plot.

**Files.**
- `ping_pong_standard.c` standard `MPI_Send` / `MPI_Recv`.
- `ping_pong_synchronous.c` `MPI_Ssend` (rendez-vous protocol).
- `ping_pong_buffered.c` `MPI_Bsend` with explicit `MPI_Buffer_attach`.
- `ping_pong_nonblocking.c` `MPI_Isend` / `MPI_Irecv` / `MPI_Waitall`.
- `Makefile` build with `mpicc -O2 -Wall -std=c99`.
- `report.pdf` original problem statement and full writeup with the bandwidth table and the three-regime discussion.

**Acknowledgments.** Course of Prof. Karim Habib Omar Hasnaoui, M1 QDCS, Université Paris-Saclay (IJCLab).
