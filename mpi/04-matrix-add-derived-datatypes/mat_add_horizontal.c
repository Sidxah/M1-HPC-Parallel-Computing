/*
 * Problem 4: Matrix Addition/Subtraction, Horizontal Slices (MPI)
 * Course: MPI Parallel Computing, Paris-Saclay / IJCLab
 * Author: Sid Ahmed BOUAMAMA
 *
 * Parallelization using horizontal (row-block) slices.
 * Process 0 owns A and B, scatters horizontal slices to all processes.
 * Each process computes its local addition/subtraction, then results
 * are gathered back to process 0 for verification.
 *
 * Derived datatype: MPI_Type_contiguous for a row block (mandatory).
 *
 * Usage: mpirun -np P ./mat_add_horizontal <N>
 *   where N must be divisible by P.
 *
 * Adapted from TP5 matrix_products.c horizontal scatter pattern.
 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <mpi.h>

/* Initialize matrix with deterministic values */
void matrix_init(double *M, int N, double base) {
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++)
            M[i * N + j] = base + (double)(i * N + j + 1);
}

/* Print matrix (small sizes only) */
void matrix_print(const char *name, double *M, int N) {
    if (N > 16) return;
    printf("Matrix %s:\n", name);
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++)
            printf("%8.1f ", M[i * N + j]);
        printf("\n");
    }
    printf("\n");
}

int main(int argc, char *argv[]) {
    int rank, size, N, NL;
    double *A = NULL, *B = NULL;
    double *C_add = NULL, *C_sub = NULL;
    double *AL, *BL, *CL_add, *CL_sub;
    MPI_Datatype type_row_block;
    double t_start, t_end, t_elapsed;

    /* Initialize MPI */
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    /* Read matrix size from command line (rank 0) then broadcast */
    if (rank == 0) {
        if (argc < 2) {
            fprintf(stderr, "Usage: mpirun -np P %s <N>\n", argv[0]);
            MPI_Abort(MPI_COMM_WORLD, 1);
        }
        N = atoi(argv[1]);
        if (N <= 0) {
            fprintf(stderr, "Error: N must be positive\n");
            MPI_Abort(MPI_COMM_WORLD, 1);
        }
    }
    MPI_Bcast(&N, 1, MPI_INT, 0, MPI_COMM_WORLD);

    /* Check divisibility */
    if (N % size != 0) {
        if (rank == 0)
            fprintf(stderr, "Error: N=%d not divisible by nprocs=%d\n", N, size);
        MPI_Abort(MPI_COMM_WORLD, 1);
    }
    NL = N / size;  /* Number of rows per process */

    /* === Create derived datatype: row block of NL rows x N columns === */
    /* MPI_Type_contiguous groups NL*N contiguous doubles into one unit */
    MPI_Type_contiguous(NL * N, MPI_DOUBLE, &type_row_block);
    MPI_Type_commit(&type_row_block);

    /* Process 0 initializes full matrices A and B */
    if (rank == 0) {
        A = (double *)malloc(N * N * sizeof(double));
        B = (double *)malloc(N * N * sizeof(double));
        C_add = (double *)malloc(N * N * sizeof(double));
        C_sub = (double *)malloc(N * N * sizeof(double));
        if (!A || !B || !C_add || !C_sub) {
            fprintf(stderr, "Error: memory allocation failed on rank 0\n");
            MPI_Abort(MPI_COMM_WORLD, 1);
        }
        matrix_init(A, N, 0.0);
        matrix_init(B, N, 1000.0);
        matrix_print("A", A, N);
        matrix_print("B", B, N);
    }

    /* Allocate local buffers for each process */
    AL     = (double *)malloc(NL * N * sizeof(double));
    BL     = (double *)malloc(NL * N * sizeof(double));
    CL_add = (double *)malloc(NL * N * sizeof(double));
    CL_sub = (double *)malloc(NL * N * sizeof(double));
    if (!AL || !BL || !CL_add || !CL_sub) {
        fprintf(stderr, "Error: memory allocation failed on rank %d\n", rank);
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    /* Synchronize before timing */
    MPI_Barrier(MPI_COMM_WORLD);
    t_start = MPI_Wtime();

    /* === Scatter horizontal slices of A and B === */
    /* Using the derived type: send 1 type_row_block per process */
    MPI_Scatter(A, 1, type_row_block, AL, 1, type_row_block,
                0, MPI_COMM_WORLD);
    MPI_Scatter(B, 1, type_row_block, BL, 1, type_row_block,
                0, MPI_COMM_WORLD);

    /* === Local computation: addition and subtraction === */
    for (int i = 0; i < NL * N; i++) {
        CL_add[i] = AL[i] + BL[i];
        CL_sub[i] = AL[i] - BL[i];
    }

    /* === Gather results back to process 0 === */
    MPI_Gather(CL_add, 1, type_row_block, C_add, 1, type_row_block,
               0, MPI_COMM_WORLD);
    MPI_Gather(CL_sub, 1, type_row_block, C_sub, 1, type_row_block,
               0, MPI_COMM_WORLD);

    MPI_Barrier(MPI_COMM_WORLD);
    t_end = MPI_Wtime();
    t_elapsed = t_end - t_start;

    /* === Verification on process 0 === */
    if (rank == 0) {
        double err_add = 0.0, err_sub = 0.0;
        for (int i = 0; i < N * N; i++) {
            double expected_add = A[i] + B[i];
            double expected_sub = A[i] - B[i];
            if (fabs(C_add[i] - expected_add) > err_add)
                err_add = fabs(C_add[i] - expected_add);
            if (fabs(C_sub[i] - expected_sub) > err_sub)
                err_sub = fabs(C_sub[i] - expected_sub);
        }

        matrix_print("C = A + B (horizontal)", C_add, N);
        matrix_print("D = A - B (horizontal)", C_sub, N);

        printf("=== Horizontal Slices, MPI Matrix Add/Sub ===\n");
        printf("Matrix size: %d x %d\n", N, N);
        printf("Processes:   %d\n", size);
        printf("Rows/proc:   %d\n", NL);
        printf("Max error (addition):     %.2e\n", err_add);
        printf("Max error (subtraction):  %.2e\n", err_sub);
        if (err_add < 1e-10 && err_sub < 1e-10)
            printf("Verification: PASSED\n");
        else
            printf("Verification: FAILED\n");
        printf("Elapsed time: %.6f s\n", t_elapsed);

        free(A); free(B); free(C_add); free(C_sub);
    }

    /* Clean up */
    free(AL); free(BL); free(CL_add); free(CL_sub);
    MPI_Type_free(&type_row_block);
    MPI_Finalize();
    return 0;
}
