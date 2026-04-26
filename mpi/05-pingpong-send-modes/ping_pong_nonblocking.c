/*
 * ping_pong_nonblocking.c - Ping-Pong with MPI_Isend/MPI_Irecv
 * Both processes post Irecv + Isend, then Waitall.
 * Needs separate send/recv buffers.
 *
 * Compile: mpicc -O2 -Wall -std=c99 -o ping_pong_nonblocking ping_pong_nonblocking.c -lm
 * Run:     mpirun -np 2 ./ping_pong_nonblocking
 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <mpi.h>

#define NB_TESTS      10
#define NB_VALUES_MAX 7000000
#define NB_WARMUP     5
#define NB_REPEAT     10
#define TAG           99

int main(int argc, char *argv[]) {
    int rank, size;
    int nb_values[NB_TESTS] = {0, 1, 10, 100, 1000, 10000,
                                100000, 1000000, 3000000, 7000000};
    double *send_buf = NULL;
    double *recv_buf = NULL;
    MPI_Request requests[2];
    MPI_Status statuses[2];

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (size != 2) {
        if (rank == 0)
            fprintf(stderr, "Error: exactly 2 processes required.\n");
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    /* Need separate buffers: can't touch send_buf until Wait finishes */
    send_buf = (double *)malloc(NB_VALUES_MAX * sizeof(double));
    recv_buf = (double *)malloc(NB_VALUES_MAX * sizeof(double));
    if (!send_buf || !recv_buf) {
        fprintf(stderr, "Rank %d: malloc failed\n", rank);
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    if (rank == 0) {
        srand(42);
        for (int i = 0; i < NB_VALUES_MAX; i++)
            send_buf[i] = rand() / (RAND_MAX + 1.);
    }

    if (rank == 0)
        printf("mode,nb_values,bytes,time_s,bandwidth_MBs\n");

    int partner = (rank == 0) ? 1 : 0;

    for (int t = 0; t < NB_TESTS; t++) {
        int n = nb_values[t];
        double bytes = 2.0 * n * sizeof(double);

        /* Warmup */
        for (int w = 0; w < NB_WARMUP; w++) {
            MPI_Irecv(recv_buf, n, MPI_DOUBLE, partner, TAG,
                      MPI_COMM_WORLD, &requests[0]);
            MPI_Isend(send_buf, n, MPI_DOUBLE, partner, TAG,
                      MPI_COMM_WORLD, &requests[1]);
            MPI_Waitall(2, requests, statuses);

            /* Swap buffers for next iteration */
            double *tmp = send_buf;
            send_buf = recv_buf;
            recv_buf = tmp;
        }
        MPI_Barrier(MPI_COMM_WORLD);

        /* Timed repetitions */
        double t_start = MPI_Wtime();
        for (int r = 0; r < NB_REPEAT; r++) {
            /* Post receive first, then send */
            MPI_Irecv(recv_buf, n, MPI_DOUBLE, partner, TAG,
                      MPI_COMM_WORLD, &requests[0]);
            MPI_Isend(send_buf, n, MPI_DOUBLE, partner, TAG,
                      MPI_COMM_WORLD, &requests[1]);
            MPI_Waitall(2, requests, statuses);

            /* Pointer swap instead of copying */
            double *tmp = send_buf;
            send_buf = recv_buf;
            recv_buf = tmp;
        }
        double t_end = MPI_Wtime();
        double elapsed = (t_end - t_start) / NB_REPEAT;

        if (rank == 0) {
            double bw = (elapsed > 0.0) ? bytes / 1e6 / elapsed : 0.0;
            printf("nonblocking,%d,%.0f,%.9f,%.2f\n", n, bytes, elapsed, bw);
        }
    }

    free(send_buf);
    free(recv_buf);
    MPI_Finalize();
    return 0;
}
