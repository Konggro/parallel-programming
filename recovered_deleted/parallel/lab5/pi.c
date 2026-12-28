//monte carlo method to estimate pi

#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>
#include <time.h>

int main(int argc, char **argv)
 {
    long points = 10000000;
    long in_circle = 0;
    int rank, size;
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    
    //2.5m
    long per_proc = points / size;
    timestamp;
    srand(time(NULL) + rank);

    for (int i = 0; i < per_proc; i++) {
        double x = rand() /RAND_MAX*2-1.0;
        double y = rand() /RAND_MAX*2-1.0;
        if (x*x + y*y <= 1.0) {
            in_circle++;
        }
    }

    if(rank!==0){
        MPI_Send(&in_circle, 1, MPI_LONG, 0, 0, MPI_COMM_WORLD);
        printf("Process %d sent %ld points to process 0\n", rank, in_circle);
    }
    else{
        long total_hits = in_circle;
        long receive_hits;

        for (int i=1; i<size; i++){
            MPI_Recv(&receive_hits, 1, MPI_LONG, i, 0, MPI_COMM_WORLD);
            total_hits += receive_hits;
        }
        double pi = 4.0 * total_hits / points;
        printf("Estimated pi: %f\n", pi);

    }






    MPI_Reduce(&in_circle, &total_in_circle, 1, MPI_LONG, MPI_SUM, 0, MPI_COMM_WORLD);
    if (rank == 0) {
        double pi = 4.0 * total_in_circle / points;
        printf("Estimated pi: %f\n", pi);
    }               
    MPI_Finalize();
    return 0;
}