#include <iostream>
#include <vector>
#include <thread>
#include <numeric>
#include <chrono>
#include <cmath>
#include <fstream>
#include <omp.h>

using namespace std;
using namespace std::chrono;

const size_t SIZE = 80000000;

double serial_sum(const vector<double>& A)
{
    double sum = 0.0;

    for(size_t i = 0; i < A.size(); i++)
    {
        sum += A[i];
    }

    return sum;
}

double openmp_sum(const vector<double>& A)
{
    double sum = 0.0;

    #pragma omp parallel for reduction(+:sum)
    for(long long i = 0; i < (long long)A.size(); i++)
    {
        sum += A[i];
    }

    return sum;
}

void my_partial_sum(
    const vector<double>& A,
    size_t start,
    size_t end,
    double& result)
{
    result = 0.0;

    for(size_t i = start; i < end; i++)
    {
        result += A[i];
    }
}

double thread_sum(const vector<double>& A, int num_threads)
{
    vector<thread> threads;
    vector<double> partials(num_threads, 0.0);

    size_t chunk = A.size() / num_threads;

    for(int t = 0; t < num_threads; t++)
    {
        size_t start = t * chunk;

        size_t end =
            (t == num_threads - 1)
            ? A.size()
            : start + chunk;

        threads.emplace_back(
            my_partial_sum,
            cref(A),
            start,
            end,
            ref(partials[t]));
    }

    for(auto& t : threads)
    {
        t.join();
    }

    return accumulate(partials.begin(), partials.end(), 0.0);
}

void serial_transform(vector<double>& A)
{
    for(size_t i = 0; i < A.size(); i++)
    {
        A[i] = sin(A[i]) * 0.5 + 0.25;
    }
}

void openmp_transform(vector<double>& A)
{
    #pragma omp parallel for
    for(long long i = 0; i < (long long)A.size(); i++)
    {
        A[i] = sin(A[i]) * 0.5 + 0.25;
    }
}

void my_partial_transform(
    vector<double>& A,
    size_t start,
    size_t end)
{
    for(size_t i = start; i < end; i++)
    {
        A[i] = sin(A[i]) * 0.5 + 0.25;
    }
}

void thread_transform(vector<double>& A, int num_threads)
{
    vector<thread> threads;

    size_t chunk = A.size() / num_threads;

    for(int t = 0; t < num_threads; t++)
    {
        size_t start = t * chunk;

        size_t end =
            (t == num_threads - 1)
            ? A.size()
            : start + chunk;

        threads.emplace_back(
            my_partial_transform,
            ref(A),
            start,
            end);
    }

    for(auto& t : threads)
    {
        t.join();
    }
}

int main()
{
    vector<double> A(SIZE, 1.0);

    ofstream csv("results.csv");

    csv << "workload,impl,threads,size,run_i,elapsed_ms,notes\n";

    auto start = steady_clock::now();
    double s1 = serial_sum(A);
    auto end = steady_clock::now();

    double elapsed = duration<double, milli>(end - start).count();

    cout << "Serial Sum = " << s1 << endl;

    csv << "sum,serial,1,"
        << SIZE << ",0,"
        << elapsed << ",res="
        << s1 << "\n";

    start = steady_clock::now();
    double s2 = openmp_sum(A);
    end = steady_clock::now();

    elapsed = duration<double, milli>(end - start).count();

    cout << "OpenMP Sum = " << s2 << endl;

    csv << "sum,openmp,"
        << omp_get_max_threads() << ","
        << SIZE << ",0,"
        << elapsed << ",res="
        << s2 << "\n";

    int num_threads = thread::hardware_concurrency();

    if(num_threads == 0)
    {
        num_threads = 4;
    }

    start = steady_clock::now();
    double s3 = thread_sum(A, num_threads);
    end = steady_clock::now();

    elapsed = duration<double, milli>(end - start).count();

    cout << "Thread Sum = " << s3 << endl;

    csv << "sum,threads,"
        << num_threads << ","
        << SIZE << ",0,"
        << elapsed << ",res="
        << s3 << "\n";

    vector<double> B(SIZE, 1.0);

    start = steady_clock::now();
    serial_transform(B);
    end = steady_clock::now();

    elapsed = duration<double, milli>(end - start).count();

    csv << "transform,serial,1,"
        << SIZE << ",0,"
        << elapsed << ",done\n";

    cout << "Serial Transform Done" << endl;

    vector<double> C(SIZE, 1.0);

    start = steady_clock::now();
    openmp_transform(C);
    end = steady_clock::now();

    elapsed = duration<double, milli>(end - start).count();

    csv << "transform,openmp,"
        << omp_get_max_threads() << ","
        << SIZE << ",0,"
        << elapsed << ",done\n";

    cout << "OpenMP Transform Done" << endl;

    vector<double> D(SIZE, 1.0);

    start = steady_clock::now();
    thread_transform(D, num_threads);
    end = steady_clock::now();

    elapsed = duration<double, milli>(end - start).count();

    csv << "transform,threads,"
        << num_threads << ","
        << SIZE << ",0,"
        << elapsed << ",done\n";

    cout << "Thread Transform Done" << endl;

    csv.close();

    cout << "results.csv created successfully." << endl;

    return 0;
}