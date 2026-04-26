/*
 * wallis_seq.c, Sequential computation of π using the Wallis formula
 *
 * Wallis formula:  π = 2 × ∏(n=1..N) 4n² / (4n² - 1)
 *
 * Author: Sid Ahmed BOUAMAMA
 * Course: MPI Parallel Computing, Paris-Saclay / IJCLab
 */

#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

int main(int argc, char *argv[])
{
    long long N = 300000000LL; /* default: 3×10^8 terms */
    if (argc > 1)
        N = atoll(argv[1]);

    printf("Wallis sequential: N = %lld terms\n", N);

    /* Timing */
    struct timespec ts_start, ts_end;
    clock_gettime(CLOCK_MONOTONIC, &ts_start);

    /* Compute Wallis product */
    double product = 1.0;
    for (long long n = 1; n <= N; n++) {
        double four_n2 = 4.0 * (double)n * (double)n;
        product *= four_n2 / (four_n2 - 1.0);
    }

    double pi_approx = 2.0 * product;

    clock_gettime(CLOCK_MONOTONIC, &ts_end);
    double elapsed = (ts_end.tv_sec - ts_start.tv_sec)
                   + (ts_end.tv_nsec - ts_start.tv_nsec) * 1e-9;

    double pi_ref = 4.0 * atan(1.0);

    printf("π ≈ %.15f\n", pi_approx);
    printf("Reference π = %.15f\n", pi_ref);
    printf("Difference  = %e\n", pi_approx - pi_ref);
    printf("Elapsed time = %.6f s\n", elapsed);

    /* Output CSV-friendly line for benchmarking */
    fprintf(stderr, "SEQ,1,%lld,%.6f,%.15f\n", N, elapsed, pi_approx);

    return 0;
}
