/*
 * monte_carlo_mpi.c - Parallel Monte Carlo estimation of pi using MPI
 *
 * Problem 3, MPI Parallel Computing - Paris-Saclay / IJCLab
 * Author: Sid Ahmed BOUAMAMA
 *
 * Compile: mpicc -O2 -Wall -std=c99 -o monte_carlo_mpi monte_carlo_mpi.c -lm
 * Run:     echo 100000000 | mpirun --oversubscribe -np 4 ./monte_carlo_mpi
 *   or:    mpirun --oversubscribe -np 4 ./monte_carlo_mpi 100000000
 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <mpi.h>

/* M_PI is a POSIX/BSD extension, not in standard C99. */
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

int main(int argc, char *argv[]) {
    int rank, nb_procs;
    unsigned long N;           /* Total number of random points */
    unsigned long n;           /* Local draws per process */
    unsigned long local_nr;    /* Local count inside quarter circle */
    unsigned long global_Nr;   /* Global count after reduction */
    double x, y;
    double pi_approx;
    double t_start, t_end;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &nb_procs);

    /* Process 0 reads N (from command line or keyboard) */
    if (rank == 0) {
        if (argc > 1) {
            N = strtoul(argv[1], NULL, 10);
        } else {
            printf("Enter the total number of random points N: ");
            fflush(stdout);
            if (scanf("%lu", &N) != 1) {
                fprintf(stderr, "Error: invalid input for N\n");
                MPI_Abort(MPI_COMM_WORLD, 1);
            }
        }
        printf("Monte Carlo pi estimation with %d MPI processes\n", nb_procs);
        printf("Total number of points: %lu\n", N);
    }

    /* Broadcast N to all processes */
    MPI_Bcast(&N, 1, MPI_UNSIGNED_LONG, 0, MPI_COMM_WORLD);

    /* Divide workload: each process gets N/nb_procs draws,
     * last process takes the remainder so total is exactly N */
    n = N / (unsigned long)nb_procs;
    if (rank == nb_procs - 1) {
        n = N - n * (unsigned long)(nb_procs - 1);
    }

    /* Each process gets a different seed */
    srand(42 + rank);

    /* Synchronize, then start timing */
    MPI_Barrier(MPI_COMM_WORLD);
    t_start = MPI_Wtime();

    /* Monte Carlo sampling */
    local_nr = 0;
    for (unsigned long i = 0; i < n; i++) {
        x = (double)rand() / (double)RAND_MAX;
        y = (double)rand() / (double)RAND_MAX;
        if (x * x + y * y <= 1.0) {
            local_nr++;
        }
    }

    /* Sum all local_nr into global_Nr on process 0 */
    MPI_Reduce(&local_nr, &global_Nr, 1, MPI_UNSIGNED_LONG, MPI_SUM,
               0, MPI_COMM_WORLD);

    t_end = MPI_Wtime();

    /* Process 0 computes pi and prints results */
    if (rank == 0) {
        pi_approx = 4.0 * (double)global_Nr / (double)N;
        printf("-------------------------------------\n");
        printf("Points inside quarter circle: %lu / %lu\n", global_Nr, N);
        printf("Pi approximation:  %.12f\n", pi_approx);
        printf("Reference (M_PI):  %.12f\n", M_PI);
        printf("Absolute error:    %e\n", fabs(pi_approx - M_PI));
        printf("Elapsed time:      %f seconds\n", t_end - t_start);
        printf("Number of procs:   %d\n", nb_procs);
        printf("-------------------------------------\n");
    }

    MPI_Finalize();
    return 0;
}
