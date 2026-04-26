/*
 * Problem 4: Matrix Addition/Subtraction, Vertical Slices (MPI)
 * Course: MPI Parallel Computing, Paris-Saclay / IJCLab
 * Author: Sid Ahmed BOUAMAMA
 *
 * Parallelization using vertical (column-block) slices.
 * Process 0 owns A and B, scatters vertical slices to all processes.
 * Each process computes its local addition/subtraction, then results
 * are gathered back to process 0 for verification.
 *
 * Derived datatype: MPI_Type_vector + MPI_Type_create_resized
 *   to define a vertical slice of NL columns from an N×N row-major matrix.
 *   This is the key technique from TP5 (matrix_products.c lines 104-111).
 *
 * Memory layout:
 *   Full matrix (rank 0): row-major N×N
 *   Local slice (all ranks): contiguous NL columns stored as N*NL doubles
 *     where element (i,j) of the local slice = local[i*NL + j]
 *
 * Usage: mpirun -np P ./mat_add_vertical <N>
 *   where N must be divisible by P.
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
void matrix_print(const char *name, double *M, int rows, int cols) {
    if (rows > 16 || cols > 16) return;
    printf("Matrix %s (%d x %d):\n", name, rows, cols);
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++)
            printf("%8.1f ", M[i * cols + j]);
        printf("\n");
    }
    printf("\n");
}

int main(int argc, char *argv[]) {
    int rank, size, N, NL;
    double *A = NULL, *B = NULL;
    double *C_add = NULL, *C_sub = NULL;
    double *AL, *BL, *CL_add, *CL_sub;
    MPI_Datatype type_col_block, type_col_resized;
    int double_size;
    MPI_Aint lb, extent;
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
    NL = N / size;  /* Number of columns per process */

    /* === Create derived datatype for a vertical slice === */
    /*
     * A vertical slice of NL columns in an N×N row-major matrix:
     *   - N blocks (one per row)
     *   - Each block has NL elements
     *   - Stride between blocks = N elements (full row width)
     *
     * MPI_Type_vector(count=N, blocklength=NL, stride=N, ...)
     *
     * But the default extent spans from first element to last element
     * of the pattern, which is too large for Scatter to place consecutive
     * slices correctly. We resize the extent to NL*sizeof(double) so that
     * the next "unit" in Scatter starts at the next column block.
     *
     * This is the exact technique from TP5 matrix_products.c.
     */
    MPI_Type_vector(N, NL, N, MPI_DOUBLE, &type_col_block);
    MPI_Type_size(MPI_DOUBLE, &double_size);
    lb = 0;
    extent = (MPI_Aint)double_size * NL;
    MPI_Type_create_resized(type_col_block, lb, extent, &type_col_resized);
    MPI_Type_commit(&type_col_resized);

    /* Process 0 initializes full matrices A and B */
    if (rank == 0) {
        A     = (double *)malloc(N * N * sizeof(double));
        B     = (double *)malloc(N * N * sizeof(double));
        C_add = (double *)malloc(N * N * sizeof(double));
        C_sub = (double *)malloc(N * N * sizeof(double));
        if (!A || !B || !C_add || !C_sub) {
            fprintf(stderr, "Error: memory allocation failed on rank 0\n");
            MPI_Abort(MPI_COMM_WORLD, 1);
        }
        matrix_init(A, N, 0.0);
        matrix_init(B, N, 1000.0);
        matrix_print("A", A, N, N);
        matrix_print("B", B, N, N);
    }

    /* Allocate local buffers: each process stores N rows × NL columns */
    AL     = (double *)malloc(N * NL * sizeof(double));
    BL     = (double *)malloc(N * NL * sizeof(double));
    CL_add = (double *)malloc(N * NL * sizeof(double));
    CL_sub = (double *)malloc(N * NL * sizeof(double));
    if (!AL || !BL || !CL_add || !CL_sub) {
        fprintf(stderr, "Error: memory allocation failed on rank %d\n", rank);
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    /* Synchronize before timing */
    MPI_Barrier(MPI_COMM_WORLD);
    t_start = MPI_Wtime();

    /* === Scatter vertical slices of A and B === */
    /*
     * On root: send 1 type_col_resized per process (strided access in A/B)
     * On recv: receive N*NL contiguous MPI_DOUBLEs into local buffer
     * This is the TP5 pattern: MPI_Scatter(B,1,type_slice,BL,N*NL,MPI_DOUBLE,...)
     */
    MPI_Scatter(A, 1, type_col_resized, AL, N * NL, MPI_DOUBLE,
                0, MPI_COMM_WORLD);
    MPI_Scatter(B, 1, type_col_resized, BL, N * NL, MPI_DOUBLE,
                0, MPI_COMM_WORLD);

    /* === Local computation: addition and subtraction === */
    for (int i = 0; i < N * NL; i++) {
        CL_add[i] = AL[i] + BL[i];
        CL_sub[i] = AL[i] - BL[i];
    }

    /* === Gather results back to process 0 === */
    /*
     * Each process sends N*NL contiguous doubles.
     * Root receives using the resized type to interleave columns correctly.
     * This is the TP5 pattern: MPI_Gather(CL,NL*N,MPI_DOUBLE,C,1,type_slice,...)
     */
    MPI_Gather(CL_add, N * NL, MPI_DOUBLE, C_add, 1, type_col_resized,
               0, MPI_COMM_WORLD);
    MPI_Gather(CL_sub, N * NL, MPI_DOUBLE, C_sub, 1, type_col_resized,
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

        matrix_print("C = A + B (vertical)", C_add, N, N);
        matrix_print("D = A - B (vertical)", C_sub, N, N);

        printf("=== Vertical Slices, MPI Matrix Add/Sub ===\n");
        printf("Matrix size: %d x %d\n", N, N);
        printf("Processes:   %d\n", size);
        printf("Cols/proc:   %d\n", NL);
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
    MPI_Type_free(&type_col_block);
    MPI_Type_free(&type_col_resized);
    MPI_Finalize();
    return 0;
}
