/*
 * Problem 4: Matrix Addition/Subtraction, Sequential Version
 * Course: MPI Parallel Computing, Paris-Saclay / IJCLab
 * Author: Sid Ahmed BOUAMAMA
 *
 * Sequential reference implementation for speedup comparison.
 * Computes C = A + B and D = A - B for square matrices of size N.
 *
 * Usage: ./mat_add_seq <N>
 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

/* Initialize matrix with deterministic values: M[i][j] = base + i*N + j + 1 */
void matrix_init(double *M, int N, double base) {
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++)
            M[i * N + j] = base + (double)(i * N + j + 1);
}

/* Print matrix (for small sizes only) */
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
    int N;
    double *A, *B, *C, *D;
    double elapsed;

    if (argc < 2) {
        fprintf(stderr, "Usage: %s <N>\n", argv[0]);
        return 1;
    }
    N = atoi(argv[1]);
    if (N <= 0) {
        fprintf(stderr, "Error: N must be positive\n");
        return 1;
    }

    /* Allocate matrices */
    A = (double *)malloc(N * N * sizeof(double));
    B = (double *)malloc(N * N * sizeof(double));
    C = (double *)malloc(N * N * sizeof(double));
    D = (double *)malloc(N * N * sizeof(double));
    if (!A || !B || !C || !D) {
        fprintf(stderr, "Error: memory allocation failed\n");
        return 1;
    }

    /* Initialize A and B */
    matrix_init(A, N, 0.0);
    matrix_init(B, N, 1000.0);

    matrix_print("A", A, N);
    matrix_print("B", B, N);

    /* Timed computation: C = A + B, D = A - B */
    clock_t clk_start = clock();

    for (int i = 0; i < N * N; i++) {
        C[i] = A[i] + B[i];
        D[i] = A[i] - B[i];
    }

    clock_t clk_end = clock();
    elapsed = (double)(clk_end - clk_start) / CLOCKS_PER_SEC;

    matrix_print("C = A + B", C, N);
    matrix_print("D = A - B", D, N);

    /* Verification */
    double err_add = 0.0, err_sub = 0.0;
    for (int i = 0; i < N * N; i++) {
        double expected_add = A[i] + B[i];
        double expected_sub = A[i] - B[i];
        if (fabs(C[i] - expected_add) > err_add)
            err_add = fabs(C[i] - expected_add);
        if (fabs(D[i] - expected_sub) > err_sub)
            err_sub = fabs(D[i] - expected_sub);
    }

    printf("=== Sequential Matrix Addition/Subtraction ===\n");
    printf("Matrix size: %d x %d\n", N, N);
    printf("Max error (addition):     %.2e\n", err_add);
    printf("Max error (subtraction):  %.2e\n", err_sub);
    printf("Elapsed time: %.6f s\n", elapsed);

    /* Clean up */
    free(A); free(B); free(C); free(D);
    return 0;
}
