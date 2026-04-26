/*
 * wallis_mpi.c, Parallel computation of π using the Wallis formula with MPI
 *
 * Wallis formula:  π = 2 × ∏(n=1..N) 4n² / (4n² - 1)
 *
 * Parallelization strategy:
 *   - The index range [1..N] is block-distributed across P processes.
 *   - Each process computes a partial product over its assigned indices.
 *   - A global product reduction (MPI_Reduce with MPI_PROD) gathers
 *     all partial products on rank 0, which multiplies by 2 to obtain π.
 *
 * This pattern is adapted from TP3 (pi.c) but uses MPI_PROD instead of MPI_SUM.
 *
 * Author: Sid Ahmed BOUAMAMA
 * Course: MPI Parallel Computing, Paris-Saclay / IJCLab
 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <mpi.h>

int main(int argc, char *argv[])
{
    int rank, nb_procs;
    long long N = 300000000LL; /* default: 3×10^8 terms */

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &nb_procs);

    /* Accept N as command-line argument */
    if (argc > 1)
        N = atoll(argv[1]);

    if (rank == 0)
        printf("Wallis MPI: N = %lld terms, %d processes\n", N, nb_procs);

    /* ─── Block distribution of indices [1..N] ─── */
    /* Adapted from TP3 pi.c progressive distribution pattern.
     * Each process handles indices from (begin+1) to end, where:
     *   begin = (rank * N) / nb_procs
     *   end   = ((rank+1) * N) / nb_procs
     * This ensures balanced load even when N is not divisible by nb_procs. */
    long long begin = (rank * N) / nb_procs;       /* 0-based start (exclusive) */
    long long end   = ((rank + 1) * N) / nb_procs; /* 0-based end (inclusive)   */

    /* Indices in the Wallis product run from n=1 to N.
     * Process 'rank' handles n = begin+1, begin+2, ..., end.
     * (begin is 0-based offset; the actual Wallis index is n = offset + 1) */

    /* Synchronize before timing */
    MPI_Barrier(MPI_COMM_WORLD);
    double t_start = MPI_Wtime();

    /* ─── Compute local partial product ─── */
    double local_product = 1.0;
    for (long long n = begin + 1; n <= end; n++) {
        double four_n2 = 4.0 * (double)n * (double)n;
        local_product *= four_n2 / (four_n2 - 1.0);
    }

    /* ─── Reduce: global product on rank 0 ─── */
    /* Key: MPI_PROD (not MPI_SUM), this is the critical distinction for Wallis */
    double global_product;
    MPI_Reduce(&local_product, &global_product, 1, MPI_DOUBLE, MPI_PROD,
               0, MPI_COMM_WORLD);

    double t_end = MPI_Wtime();
    double elapsed = t_end - t_start;

    /* ─── Rank 0 prints results ─── */
    if (rank == 0) {
        double pi_approx = 2.0 * global_product;
        double pi_ref = 4.0 * atan(1.0);

        printf("π ≈ %.15f\n", pi_approx);
        printf("Reference π = %.15f\n", pi_ref);
        printf("Difference  = %e\n", pi_approx - pi_ref);
        printf("Elapsed time = %.6f s\n", elapsed);

        /* CSV output for benchmarking (on stderr) */
        fprintf(stderr, "MPI,%d,%lld,%.6f,%.15f\n",
                nb_procs, N, elapsed, pi_approx);
    }

    MPI_Finalize();
    return 0;
}
