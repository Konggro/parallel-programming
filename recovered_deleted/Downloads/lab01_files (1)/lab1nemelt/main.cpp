#include <iostream>
#include <vector>
#include <thread>
#include <chrono>
#include <omp.h>

using namespace std;

// Sequential multiplication
void matmul_seq(const vector<vector<float>>& A,
                const vector<vector<float>>& B,
                vector<vector<float>>& C,
                int N) {
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            float sum = 0.0f;
            for (int k = 0; k < N; ++k) {
                sum += A[i][k] * B[k][j];
            }
            C[i][j] = sum;
        }
    }
}

// Worker for one thread: compute rows [rowStart, rowEnd)
void matmul_worker(const vector<vector<float>>& A,
                   const vector<vector<float>>& B,
                   vector<vector<float>>& C,
                   int N,
                   int rowStart,
                   int rowEnd) {
    for (int i = rowStart; i < rowEnd; ++i) {
        for (int j = 0; j < N; ++j) {
            float sum = 0.0f;
            for (int k = 0; k < N; ++k) {
                sum += A[i][k] * B[k][j];
            }
            C[i][j] = sum;
        }
    }
}

// Multithreading using std::thread
void matmul_threads(const vector<vector<float>>& A,
                    const vector<vector<float>>& B,
                    vector<vector<float>>& C,
                    int N,
                    int numThreads) {
    vector<thread> threads;
    threads.reserve(numThreads);

    int rowsPerThread = N / numThreads;
    int extra = N % numThreads;
    int currentRow = 0;

    for (int t = 0; t < numThreads; ++t) {
        int start = currentRow;
        int count = rowsPerThread + (t < extra ? 1 : 0);
        int end = start + count;
        currentRow = end;

        threads.emplace_back(matmul_worker, cref(A), cref(B), ref(C), N, start, end);
    }

    for (auto& th : threads) {
        th.join();
    }
}

// OpenMP implementation
void matmul_omp(const vector<vector<float>>& A,
                const vector<vector<float>>& B,
                vector<vector<float>>& C,
                int N,
                int numThreads) {
    omp_set_num_threads(numThreads);
#pragma omp parallel for
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            float sum = 0.0f;
            for (int k = 0; k < N; ++k) {
                sum += A[i][k] * B[k][j];
            }
            C[i][j] = sum;
        }
    }
}

int main() {
    int N;
    cout << "N = ";
    cin >> N;

    if (N <= 0) {
        cout << "N>0 baih yostoi." << endl;
        return 0;
    }

    int numThreads;
    cout << "Thread / OpenMP useh too (p) = ";
    cin >> numThreads;
    if (numThreads <= 0) {
        cout << "p>0 baih yostoi." << endl;
        return 0;
    }

    vector<vector<float>> A(N, vector<float>(N));
    vector<vector<float>> B(N, vector<float>(N));
    vector<vector<float>> Bt(N, vector<float>(N)); // B matrixiin transpse
    vector<vector<float>> C(N, vector<float>(N));

    cout << "Matrix A (" << N << " x " << N << ") oruulna uu:" << endl;
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            cin >> A[i][j];
        }
    }

    cout << "Matrix B (" << N << " x " << N << ") oruulna uu:" << endl;
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            cin >> B[i][j];
        }
    }

    // B matritsiig diagonaliin daguu erguulj Bt (transpose) uusgeh
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            Bt[i][j] = B[j][i];
        }
    }

    using chrono::high_resolution_clock;
    using chrono::duration;
    using chrono::microseconds;

    // 1. Sequential : C = A * Bt
    auto t1 = high_resolution_clock::now();
    matmul_seq(A, Bt, C, N);
    auto t2 = high_resolution_clock::now();
    duration<double, microseconds::period> seq_time = t2 - t1;

    // 2. Multithreading (std::thread) : C = A * Bt
    auto t3 = high_resolution_clock::now();
    matmul_threads(A, Bt, C, N, numThreads);
    auto t4 = high_resolution_clock::now();
    duration<double, microseconds::period> mt_time = t4 - t3;

    // 3. OpenMP : C = A * Bt
    auto t5 = high_resolution_clock::now();
    matmul_omp(A, Bt, C, N, numThreads);
    auto t6 = high_resolution_clock::now();
    duration<double, microseconds::period> omp_time = t6 - t5;

    double T_seq = seq_time.count(); // microseconds
    double T_mt = mt_time.count();
    double T_omp = omp_time.count();

    double S_mt = T_seq / T_mt;
    double S_omp = T_seq / T_omp;

    double E_mt = S_mt / numThreads;
    double E_omp = S_omp / numThreads;

    cout << "\n=== Results (times in microseconds) ===\n";
    cout << "Sequential time   = " << T_seq << endl;
    cout << "Multithreading    = " << T_mt << endl;
    cout << "OpenMP            = " << T_omp << endl;

    cout << "\n=== Speedup ===\n";
    cout << "Speedup (MT)   S_mt   = " << S_mt << endl;
    cout << "Speedup (OpenMP) S_omp = " << S_omp << endl;

    cout << "\n=== Efficiency ===\n";
    cout << "Efficiency (MT)   E_mt   = " << E_mt << endl;
    cout << "Efficiency (OpenMP) E_omp = " << E_omp << endl;

    // Horigtoi C matrits hevleh shaardlagatai bol deerh kodoo ashiglaj hevlej bolno.
    // End hariutsan C-g hevleegui, gants udaa l tootsoj baina.

    return 0;
}

