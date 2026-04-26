/*
 * ring.c - MPI Ring Algorithm (Problem 1)
 * Token circulates in a ring, each process increments by 1.
 * Stops when final value is reached.
 *
 * mpicc -O2 -Wall -std=c99 -o ring ring.c
 * mpirun --oversubscribe -np 4 ./ring [final_value]
 */

#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>

#define INIT_VALUE  1000
#define DEFAULT_FINAL 1020
#define TAG_RING    42

int main(int argc, char *argv[])
{
    int rank, size, token, final_value;
    int next, prev;
    int round_count = 0;
    MPI_Status status;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (size < 2) {
        if (rank == 0)
            fprintf(stderr, "Error: need at least 2 processes\n");
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    /* optional final value from argv */
    final_value = DEFAULT_FINAL;
    if (argc > 1) {
        final_value = atoi(argv[1]);
        if (final_value <= INIT_VALUE) {
            if (rank == 0)
                fprintf(stderr, "Error: final_value (%d) must be > %d\n",
                        final_value, INIT_VALUE);
            MPI_Abort(MPI_COMM_WORLD, 2);
        }
    }

    /* ring neighbors: +size in prev to avoid negative modulo in C */
    next = (rank + 1) % size;
    prev = (rank - 1 + size) % size;

    if (rank == 0)
        printf("=== Ring Algorithm: %d processes, init=%d, final=%d ===\n",
               size, INIT_VALUE, final_value);

    double t_start = MPI_Wtime();

    /*
     * Process 0 sends first to break the symmetry and avoid deadlock
     * (otherwise all processes would block on Recv at the same time).
     * After that, everyone runs the same recv-increment-send loop.
     */
    if (rank == 0) {
        token = INIT_VALUE;
        printf("[P%d] Sending initial token = %d to P%d\n", rank, token, next);
        MPI_Send(&token, 1, MPI_INT, next, TAG_RING, MPI_COMM_WORLD);
    }

    /* main loop -- same for all processes */
    while (1) {
        MPI_Recv(&token, 1, MPI_INT, prev, TAG_RING,
                 MPI_COMM_WORLD, &status);
        round_count++;

        if (rank == 0)
            printf("[P%d] Received token = %d from P%d (round %d)\n",
                   rank, token, prev, round_count);
        else
            printf("[P%d] Received token = %d from P%d\n",
                   rank, token, prev);

        if (token >= final_value) {
            printf("[P%d] Token reached %d, stopping.\n", rank, token);
            /* propagate so next process also knows to stop */
            MPI_Send(&token, 1, MPI_INT, next, TAG_RING, MPI_COMM_WORLD);
            break;
        }

        token++;
        printf("[P%d] Forwarding token = %d to P%d\n", rank, token, next);
        MPI_Send(&token, 1, MPI_INT, next, TAG_RING, MPI_COMM_WORLD);
    }

    double t_end = MPI_Wtime();

    MPI_Barrier(MPI_COMM_WORLD);

    if (rank == 0) {
        int total = final_value - INIT_VALUE;
        printf("\n=== Summary ===\n");
        printf("Initial value : %d\n", INIT_VALUE);
        printf("Final value   : %d\n", final_value);
        printf("Total increments: %d\n", total);
        printf("Full rounds around ring: %d (+ %d extra hops)\n",
               total / size, total % size);
        printf("Elapsed time  : %.6f seconds\n", t_end - t_start);
    }

    MPI_Finalize();
    return 0;
}
