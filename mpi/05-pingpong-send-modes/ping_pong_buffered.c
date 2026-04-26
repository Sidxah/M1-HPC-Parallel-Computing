/*
 * ping_pong_buffered.c - Ping-Pong with MPI_Bsend (buffered)
 * Requires MPI_Buffer_attach/detach for the user buffer.
 *
 * Compile: mpicc -O2 -Wall -std=c99 -o ping_pong_buffered ping_pong_buffered.c -lm
 * Run:     mpirun -np 2 ./ping_pong_buffered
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
    double *values = NULL;
    MPI_Status status;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (size != 2) {
        if (rank == 0)
            fprintf(stderr, "Error: exactly 2 processes required.\n");
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    values = (double *)malloc(NB_VALUES_MAX * sizeof(double));
    if (!values) {
        fprintf(stderr, "Rank %d: malloc failed\n", rank);
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    if (rank == 0) {
        srand(42);
        for (int i = 0; i < NB_VALUES_MAX; i++)
            values[i] = rand() / (RAND_MAX + 1.);
    }

    /* Allocate MPI buffer: largest message + overhead */
    int bufsize = NB_VALUES_MAX * (int)sizeof(double) + MPI_BSEND_OVERHEAD;
    void *mpibuf = malloc(bufsize);
    if (!mpibuf) {
        fprintf(stderr, "Rank %d: buffer malloc failed\n", rank);
        MPI_Abort(MPI_COMM_WORLD, 1);
    }
    MPI_Buffer_attach(mpibuf, bufsize);

    if (rank == 0)
        printf("mode,nb_values,bytes,time_s,bandwidth_MBs\n");

    for (int t = 0; t < NB_TESTS; t++) {
        int n = nb_values[t];
        double bytes = 2.0 * n * sizeof(double);

        /* Warmup */
        for (int w = 0; w < NB_WARMUP; w++) {
            if (rank == 0) {
                MPI_Bsend(values, n, MPI_DOUBLE, 1, TAG, MPI_COMM_WORLD);
                MPI_Recv(values, n, MPI_DOUBLE, 1, TAG, MPI_COMM_WORLD, &status);
            } else {
                MPI_Recv(values, n, MPI_DOUBLE, 0, TAG, MPI_COMM_WORLD, &status);
                MPI_Bsend(values, n, MPI_DOUBLE, 0, TAG, MPI_COMM_WORLD);
            }
        }
        MPI_Barrier(MPI_COMM_WORLD);

        /* Timed repetitions */
        double t_start = MPI_Wtime();
        for (int r = 0; r < NB_REPEAT; r++) {
            if (rank == 0) {
                MPI_Bsend(values, n, MPI_DOUBLE, 1, TAG, MPI_COMM_WORLD);
                MPI_Recv(values, n, MPI_DOUBLE, 1, TAG, MPI_COMM_WORLD, &status);
            } else {
                MPI_Recv(values, n, MPI_DOUBLE, 0, TAG, MPI_COMM_WORLD, &status);
                MPI_Bsend(values, n, MPI_DOUBLE, 0, TAG, MPI_COMM_WORLD);
            }
        }
        double t_end = MPI_Wtime();
        double elapsed = (t_end - t_start) / NB_REPEAT;

        if (rank == 0) {
            double bw = (elapsed > 0.0) ? bytes / 1e6 / elapsed : 0.0;
            printf("buffered,%d,%.0f,%.9f,%.2f\n", n, bytes, elapsed, bw);
        }
    }

    /* Detach before freeing - use the returned pointer, not the original */
    void *detached_buf;
    int detached_size;
    MPI_Buffer_detach(&detached_buf, &detached_size);
    free(detached_buf);

    free(values);
    MPI_Finalize();
    return 0;
}
