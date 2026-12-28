#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define N         4096
#define C         0.25
#define TEMP_LEFT 100.0

int main(int argc, char *argv[]) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    int time_steps = 10000000;
    if (argc > 1) time_steps = atoi(argv[1]);

    int local_n = N / size;

    // Allocate arrays with ghost cells on each side
    double *current = (double *)calloc(local_n + 2, sizeof(double));
    double *next    = (double *)calloc(local_n + 2, sizeof(double));
    // current[0] and current[local_n+1] are ghost cells

    // Initialize: Rank 0 left boundary = 100, rest = 0
    if (rank == 0) {
        current[1] = TEMP_LEFT;  // index 1 is the first real cell
    }

    if (rank == 0) {
        printf("MPI Heat Diffusion: N=%d, processes=%d, local_n=%d, steps=%d, C=%.2f\n",
               N, size, local_n, time_steps, C);
    }

    for (int step = 0; step < time_steps; step++) {
        // Exchange boundary (ghost cell) values with neighbors
        MPI_Request reqs[4];
        int nreqs = 0;

        // Send right boundary to right neighbor, receive into left ghost from left neighbor
        if (rank > 0) {
            MPI_Isend(&current[1],        1, MPI_DOUBLE, rank - 1, 0, MPI_COMM_WORLD, &reqs[nreqs++]);
            MPI_Irecv(&current[0],        1, MPI_DOUBLE, rank - 1, 1, MPI_COMM_WORLD, &reqs[nreqs++]);
        }
        if (rank < size - 1) {
            MPI_Isend(&current[local_n],  1, MPI_DOUBLE, rank + 1, 1, MPI_COMM_WORLD, &reqs[nreqs++]);
            MPI_Irecv(&current[local_n+1],1, MPI_DOUBLE, rank + 1, 0, MPI_COMM_WORLD, &reqs[nreqs++]);
        }
        MPI_Waitall(nreqs, reqs, MPI_STATUSES_IGNORE);

        // Compute next temperature using Finite Difference Method
        for (int i = 1; i <= local_n; i++) {
            double left  = (i == 1 && rank == 0) ? TEMP_LEFT : current[i - 1];
            double right = (i == local_n && rank == size - 1) ? 0.0 : current[i + 1];

            next[i] = current[i] + C * (left - 2.0 * current[i] + right);
        }

        // Keep left boundary fixed at 100 for rank 0
        if (rank == 0) next[1] = TEMP_LEFT;

        // Swap pointers
        double *tmp = current;
        current = next;
        next = tmp;
    }

    // Gather all results to rank 0
    double *all_temps = NULL;
    double *local_data = &current[1];  // real cells start at index 1

    if (rank == 0) {
        all_temps = (double *)malloc(N * sizeof(double));
    }

    MPI_Gather(local_data, local_n, MPI_DOUBLE,
               all_temps, local_n, MPI_DOUBLE,
               0, MPI_COMM_WORLD);

    // Rank 0 writes output.csv
    if (rank == 0) {
        char filename[64];
        snprintf(filename, sizeof(filename), "output_%d_steps.csv", time_steps);
        FILE *fp = fopen(filename, "w");
        if (!fp) { perror("fopen"); MPI_Abort(MPI_COMM_WORLD, 1); }

        fprintf(fp, "position,temperature\n");
        for (int i = 0; i < N; i++) {
            fprintf(fp, "%d,%.6f\n", i, all_temps[i]);
        }
        fclose(fp);
        printf("Results written to %s\n", filename);
        free(all_temps);
    }

    free(current);
    free(next);
    MPI_Finalize();
    return 0;
}
