#include <mpi.h>
#include <iostream>
#include <vector>
#include <fstream>
#include <iomanip>
#include <cstdlib>

using namespace std;

const int N = 4096;
const double C = 0.25;

int main(int argc, char** argv)
{
    MPI_Init(&argc, &argv);

    int rank, size;

    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (size != 4)
    {
        if (rank == 0)
        {
            cout << "Энэ лабораторийн шаардлагаар програмыг 4 процессоор ажиллуулна." << endl;
            cout << "Жишээ: mpirun -n 4 ./heat_mpi 1000" << endl;
        }

        MPI_Finalize();
        return 1;
    }

    int steps = 1000000;

    if (argc >= 2)
    {
        steps = atoi(argv[1]);
    }

    const int local_n = N / size;

    // +2 ghost cell:
    // current_temp[0] = зүүн хөршөөс ирэх boundary
    // current_temp[local_n + 1] = баруун хөршөөс ирэх boundary
    vector<double> current_temp(local_n + 2, 0.0);
    vector<double> next_temp(local_n + 2, 0.0);

    if (rank == 0)
    {
        current_temp[1] = 100.0;
    }

    double start_time = MPI_Wtime();

    for (int step = 0; step < steps; step++)
    {
        int left_rank = rank - 1;
        int right_rank = rank + 1;

        MPI_Request requests[4];
        int req_count = 0;

        if (left_rank >= 0)
        {
            MPI_Isend(
                &current_temp[1],
                1,
                MPI_DOUBLE,
                left_rank,
                0,
                MPI_COMM_WORLD,
                &requests[req_count++]
            );

            MPI_Irecv(
                &current_temp[0],
                1,
                MPI_DOUBLE,
                left_rank,
                1,
                MPI_COMM_WORLD,
                &requests[req_count++]
            );
        }
        else
        {
            current_temp[0] = 100.0;
        }

        if (right_rank < size)
        {
            MPI_Isend(
                &current_temp[local_n],
                1,
                MPI_DOUBLE,
                right_rank,
                1,
                MPI_COMM_WORLD,
                &requests[req_count++]
            );

            MPI_Irecv(
                &current_temp[local_n + 1],
                1,
                MPI_DOUBLE,
                right_rank,
                0,
                MPI_COMM_WORLD,
                &requests[req_count++]
            );
        }
        else
        {
            current_temp[local_n + 1] = 0.0;
        }

        if (req_count > 0)
        {
            MPI_Waitall(req_count, requests, MPI_STATUSES_IGNORE);
        }

        for (int i = 1; i <= local_n; i++)
        {
            next_temp[i] =
                current_temp[i] +
                C * (
                    current_temp[i - 1]
                    - 2.0 * current_temp[i]
                    + current_temp[i + 1]
                );
        }

        if (rank == 0)
        {
            next_temp[1] = 100.0;
        }

        current_temp.swap(next_temp);
    }

    double end_time = MPI_Wtime();

    vector<double> local_result(local_n);

    for (int i = 0; i < local_n; i++)
    {
        local_result[i] = current_temp[i + 1];
    }

    vector<double> global_result;

    if (rank == 0)
    {
        global_result.resize(N);
    }

    MPI_Gather(
        local_result.data(),
        local_n,
        MPI_DOUBLE,
        global_result.data(),
        local_n,
        MPI_DOUBLE,
        0,
        MPI_COMM_WORLD
    );

    if (rank == 0)
    {
        string output_name = "output_" + to_string(steps) + ".csv";

        ofstream file(output_name);

        file << "position,temperature\n";

        for (int i = 0; i < N; i++)
        {
            file << i << "," << fixed << setprecision(6) << global_result[i] << "\n";
        }

        file.close();

        cout << "MPI heat diffusion дууслаа." << endl;
        cout << "Steps = " << steps << endl;
        cout << "N = " << N << endl;
        cout << "Processes = " << size << endl;
        cout << "local_n = " << local_n << endl;
        cout << "Output file = " << output_name << endl;
        cout << "Elapsed time = " << (end_time - start_time) << " seconds" << endl;
    }

    MPI_Finalize();

    return 0;
}
