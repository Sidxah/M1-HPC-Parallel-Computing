/*
 * Problem 6: Formation of 2D Sub-Communicators within a 3D Cartesian Communicator
 *
 * This program:
 *   1. Creates a 3D Cartesian topology (x-periodic, y/z non-periodic)
 *   2. Prints each process's 3D coordinates and 6 neighbors
 *   3. Forms three types of 2D sub-communicators using MPI_Cart_sub:
 *      - XY-planes (fixing z): remain_dims = {1,1,0}
 *      - XZ-planes (fixing y): remain_dims = {1,0,1}
 *      - YZ-planes (fixing x): remain_dims = {0,1,1}
 *   4. Demonstrates MPI_Bcast, MPI_Scatter, MPI_Gather on each sub-communicator
 *
 * Must be launched with a perfect cube number of processes: 8, 27, 64, ...
 *
 * Course: MPI Parallel Computing, Paris-Saclay / IJCLab
 * Professor: Karim Hasnaoui
 *
 * Compile: mpicc -O2 -Wall -std=c99 -o cartesian3d cartesian3d.c -lm
 * Run:     mpirun --oversubscribe -np 8 ./cartesian3d
 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <mpi.h>

/* Direction indices for 3D neighbors */
#define X_PREV 0
#define X_NEXT 1
#define Y_PREV 2
#define Y_NEXT 3
#define Z_PREV 4
#define Z_NEXT 5
#define NB_NEIGHBOURS 6

/**
 * Check whether n is a perfect cube.
 * Returns the cube root if yes, -1 otherwise.
 */
static int check_perfect_cube(int n) {
    int root = (int)round(cbrt((double)n));
    if (root * root * root == n)
        return root;
    return -1;
}

/**
 * Print a separator line (rank 0 only).
 */
static void print_separator(int rank, const char *title) {
    if (rank == 0) {
        printf("\n");
        printf("============================================================\n");
        printf("  %s\n", title);
        printf("============================================================\n");
    }
}

int main(int argc, char *argv[]) {
    int size, rank;
    int ndims = 3;
    int dims[3], periods[3], coords[3];
    int reorder = 0;
    int neighbour[NB_NEIGHBOURS];
    MPI_Comm comm3d;

    /* Sub-communicators for three types of 2D slices */
    MPI_Comm comm_xy, comm_xz, comm_yz;

    MPI_Init(&argc, &argv);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);

    /* ----------------------------------------------------------------
     * Step 1: Validate that the number of processes is a perfect cube
     * ---------------------------------------------------------------- */
    int cube_root = check_perfect_cube(size);
    if (cube_root < 0) {
        if (rank == 0)
            fprintf(stderr, "Error: number of processes (%d) must be a "
                    "perfect cube (8, 27, 64, ...)\n", size);
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    if (rank == 0) {
        printf("Problem 6: 3D Cartesian Topology with 2D Sub-Communicators\n");
        printf("Number of processes: %d = %d^3\n", size, cube_root);
        printf("Grid dimensions: %d x %d x %d\n", cube_root, cube_root, cube_root);
        printf("Periodicity: x=PERIODIC, y=NON-PERIODIC, z=NON-PERIODIC\n");
    }

    /* ----------------------------------------------------------------
     * Step 2: Create the 3D Cartesian topology
     *   - x-direction: periodic
     *   - y-direction: non-periodic
     *   - z-direction: non-periodic
     * ---------------------------------------------------------------- */
    dims[0] = dims[1] = dims[2] = 0;
    MPI_Dims_create(size, ndims, dims);

    periods[0] = 1;  /* x-direction: periodic */
    periods[1] = 0;  /* y-direction: non-periodic */
    periods[2] = 0;  /* z-direction: non-periodic */

    MPI_Cart_create(MPI_COMM_WORLD, ndims, dims, periods, reorder, &comm3d);

    /* Get my rank and coordinates in the 3D topology */
    MPI_Comm_rank(comm3d, &rank);
    MPI_Cart_coords(comm3d, rank, ndims, coords);

    /* ----------------------------------------------------------------
     * Step 3: Find all 6 neighbors using MPI_Cart_shift
     * ---------------------------------------------------------------- */
    /* x-direction neighbors (direction 0) */
    MPI_Cart_shift(comm3d, 0, 1, &neighbour[X_PREV], &neighbour[X_NEXT]);
    /* y-direction neighbors (direction 1) */
    MPI_Cart_shift(comm3d, 1, 1, &neighbour[Y_PREV], &neighbour[Y_NEXT]);
    /* z-direction neighbors (direction 2) */
    MPI_Cart_shift(comm3d, 2, 1, &neighbour[Z_PREV], &neighbour[Z_NEXT]);

    /* Print coordinates and neighbors for each process (ordered output) */
    for (int p = 0; p < size; p++) {
        if (rank == p) {
            printf("Rank %2d | Coords (%d,%d,%d) | Neighbors: "
                   "x-=%-3d x+=%-3d y-=%-3d y+=%-3d z-=%-3d z+=%-3d\n",
                   rank, coords[0], coords[1], coords[2],
                   neighbour[X_PREV], neighbour[X_NEXT],
                   neighbour[Y_PREV], neighbour[Y_NEXT],
                   neighbour[Z_PREV], neighbour[Z_NEXT]);
            fflush(stdout);
        }
        MPI_Barrier(comm3d);
    }

    /* ----------------------------------------------------------------
     * Step 4: Create 2D sub-communicators using MPI_Cart_sub
     *
     * remain_dims[i] = 1 means dimension i is KEPT in the sub-communicator
     * remain_dims[i] = 0 means dimension i is FIXED (used to split)
     * ---------------------------------------------------------------- */

    /* XY-planes: keep x and y, fix z -> one sub-comm per z-value */
    {
        int remain_xy[3] = {1, 1, 0};
        MPI_Cart_sub(comm3d, remain_xy, &comm_xy);
    }

    /* XZ-planes: keep x and z, fix y -> one sub-comm per y-value */
    {
        int remain_xz[3] = {1, 0, 1};
        MPI_Cart_sub(comm3d, remain_xz, &comm_xz);
    }

    /* YZ-planes: keep y and z, fix x -> one sub-comm per x-value */
    {
        int remain_yz[3] = {0, 1, 1};
        MPI_Cart_sub(comm3d, remain_yz, &comm_yz);
    }

    /* ----------------------------------------------------------------
     * Step 5: Demonstrate collective communications on sub-communicators
     * ---------------------------------------------------------------- */

    int sub_rank, sub_size;

    /* ============================
     * 5a. MPI_Bcast on XY-planes
     * ============================
     * The process at sub-rank 0 of each XY-plane broadcasts a value.
     * The broadcasted value encodes the z-coordinate of the plane.
     */
    print_separator(rank, "MPI_Bcast on XY-planes (fixing z)");
    MPI_Barrier(comm3d);

    MPI_Comm_rank(comm_xy, &sub_rank);
    MPI_Comm_size(comm_xy, &sub_size);

    double bcast_val = -1.0;
    if (sub_rank == 0) {
        /* Root of each XY-plane sets the value: 100 * (z + 1) */
        bcast_val = 100.0 * (coords[2] + 1);
    }
    MPI_Bcast(&bcast_val, 1, MPI_DOUBLE, 0, comm_xy);

    for (int p = 0; p < size; p++) {
        if (rank == p) {
            printf("  Rank %2d (%d,%d,%d) | XY-plane (z=%d) | sub_rank=%d/%d | "
                   "Bcast value = %.1f\n",
                   rank, coords[0], coords[1], coords[2],
                   coords[2], sub_rank, sub_size, bcast_val);
            fflush(stdout);
        }
        MPI_Barrier(comm3d);
    }

    /* ============================
     * 5b. MPI_Scatter on XZ-planes
     * ============================
     * The root (sub_rank 0) of each XZ-plane scatters an array to all
     * members of that plane.
     */
    print_separator(rank, "MPI_Scatter on XZ-planes (fixing y)");
    MPI_Barrier(comm3d);

    MPI_Comm_rank(comm_xz, &sub_rank);
    MPI_Comm_size(comm_xz, &sub_size);

    /* Root prepares an array of sub_size doubles */
    double *scatter_buf = NULL;
    if (sub_rank == 0) {
        scatter_buf = (double *)malloc(sub_size * sizeof(double));
        for (int i = 0; i < sub_size; i++) {
            /* Encode plane identity + element index */
            scatter_buf[i] = (coords[1] + 1) * 10.0 + (i + 1);
        }
    }

    double scatter_recv;
    MPI_Scatter(scatter_buf, 1, MPI_DOUBLE,
                &scatter_recv, 1, MPI_DOUBLE,
                0, comm_xz);

    for (int p = 0; p < size; p++) {
        if (rank == p) {
            printf("  Rank %2d (%d,%d,%d) | XZ-plane (y=%d) | sub_rank=%d/%d | "
                   "Scatter received = %.1f\n",
                   rank, coords[0], coords[1], coords[2],
                   coords[1], sub_rank, sub_size, scatter_recv);
            fflush(stdout);
        }
        MPI_Barrier(comm3d);
    }

    if (scatter_buf) free(scatter_buf);

    /* ============================
     * 5c. MPI_Gather on YZ-planes
     * ============================
     * Each process in a YZ-plane sends its global rank to the root
     * (sub_rank 0), which gathers all values into an array.
     */
    print_separator(rank, "MPI_Gather on YZ-planes (fixing x)");
    MPI_Barrier(comm3d);

    MPI_Comm_rank(comm_yz, &sub_rank);
    MPI_Comm_size(comm_yz, &sub_size);

    double send_val = (double)rank;  /* Each process sends its global rank */
    double *gather_buf = NULL;
    if (sub_rank == 0) {
        gather_buf = (double *)malloc(sub_size * sizeof(double));
    }

    MPI_Gather(&send_val, 1, MPI_DOUBLE,
               gather_buf, 1, MPI_DOUBLE,
               0, comm_yz);

    for (int p = 0; p < size; p++) {
        if (rank == p) {
            if (sub_rank == 0) {
                printf("  Rank %2d (%d,%d,%d) | YZ-plane (x=%d) | sub_rank=%d/%d | "
                       "Gathered ranks: [",
                       rank, coords[0], coords[1], coords[2],
                       coords[0], sub_rank, sub_size);
                for (int i = 0; i < sub_size; i++) {
                    printf("%.0f%s", gather_buf[i],
                           (i < sub_size - 1) ? ", " : "");
                }
                printf("]\n");
            } else {
                printf("  Rank %2d (%d,%d,%d) | YZ-plane (x=%d) | sub_rank=%d/%d | "
                       "Sent rank=%d to root\n",
                       rank, coords[0], coords[1], coords[2],
                       coords[0], sub_rank, sub_size, rank);
            }
            fflush(stdout);
        }
        MPI_Barrier(comm3d);
    }

    if (gather_buf) free(gather_buf);

    /* ----------------------------------------------------------------
     * Step 6: Summary (rank 0 only)
     * ---------------------------------------------------------------- */
    if (rank == 0) {
        printf("\n");
        printf("============================================================\n");
        printf("  Summary\n");
        printf("============================================================\n");
        printf("3D Cartesian grid: %d x %d x %d = %d processes\n",
               dims[0], dims[1], dims[2], size);
        printf("XY-planes (fix z): %d sub-communicators of %d processes each\n",
               dims[2], dims[0] * dims[1]);
        printf("XZ-planes (fix y): %d sub-communicators of %d processes each\n",
               dims[1], dims[0] * dims[2]);
        printf("YZ-planes (fix x): %d sub-communicators of %d processes each\n",
               dims[0], dims[1] * dims[2]);
        printf("============================================================\n");
    }

    /* ----------------------------------------------------------------
     * Step 7: Clean up all resources
     * ---------------------------------------------------------------- */
    MPI_Comm_free(&comm_yz);
    MPI_Comm_free(&comm_xz);
    MPI_Comm_free(&comm_xy);
    MPI_Comm_free(&comm3d);
    MPI_Finalize();

    return 0;
}
