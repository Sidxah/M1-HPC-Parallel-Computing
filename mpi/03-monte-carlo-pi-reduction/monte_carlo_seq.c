#define _POSIX_C_SOURCE 199309L
#define _GNU_SOURCE

/*
 * monte_carlo_seq.c - Sequential Monte Carlo estimation of pi
 *
 * Problem 3, MPI Parallel Computing - Paris-Saclay / IJCLab
 * Author: Sid Ahmed BOUAMAMA
 *
 * Compile: gcc -O2 -Wall -std=c99 -o monte_carlo_seq monte_carlo_seq.c -lm
 * Run:     ./monte_carlo_seq <N>
 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

/* M_PI is a POSIX/BSD extension, not in standard C99. */
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

int main(int argc, char *argv[]) {
    unsigned long N;
    unsigned long nr = 0;
    double x, y, pi_approx;
    struct timespec ts_start, ts_end;
    double elapsed;

    /* Read N from command line or use default */
    if (argc > 1) {
        N = strtoul(argv[1], NULL, 10);
    } else {
        N = 100000000UL;  /* 10^8 default */
    }

    printf("Sequential Monte Carlo pi estimation\n");
    printf("Number of random points: %lu\n", N);

    srand(42);

    clock_gettime(CLOCK_MONOTONIC, &ts_start);

    /* Monte Carlo sampling */
    for (unsigned long i = 0; i < N; i++) {
        x = (double)rand() / (double)RAND_MAX;
        y = (double)rand() / (double)RAND_MAX;
        if (x * x + y * y <= 1.0) {
            nr++;
        }
    }

    clock_gettime(CLOCK_MONOTONIC, &ts_end);

    elapsed = (ts_end.tv_sec - ts_start.tv_sec)
            + (ts_end.tv_nsec - ts_start.tv_nsec) * 1e-9;

    pi_approx = 4.0 * (double)nr / (double)N;

    printf("Points inside quarter circle: %lu\n", nr);
    printf("Pi approximation:  %.12f\n", pi_approx);
    printf("Reference (M_PI):  %.12f\n", M_PI);
    printf("Absolute error:    %e\n", fabs(pi_approx - M_PI));
    printf("Elapsed time:      %f seconds\n", elapsed);

    return 0;
}
