// F.CSM306 - Параллел ба Хуваарилагдсан тооцоолол
// ЛАБОРАТОРИ АЖИЛ №1 - Даалгавар B: Элементчилсэн хувиргалт (Element-wise Transform)
//   Transform: A[i] = sin(A[i]) * 0.5 + 0.25
//
// Compile (Linux):   g++ -O2 -std=c++20 -fopenmp -o assignment_b assignment_b_transform.cpp -lpthread
// Compile (macOS):   g++ -O2 -std=c++20 -Xpreprocessor -fopenmp -lomp -o assignment_b assignment_b_transform.cpp

#include <iostream>
#include <vector>
#include <thread>
#include <chrono>
#include <fstream>
#include <algorithm>
#include <functional>
#include <sstream>
#include <iomanip>
#include <cmath>
#include <numeric>

#ifdef _OPENMP
  #include <omp.h>
#endif

// ─────────────────────────────────────────────
// Configuration
// ─────────────────────────────────────────────
constexpr long long N      = 80'000'000;
constexpr int       WARMUP = 3;
constexpr int       RUNS   = 10;

using Clock = std::chrono::steady_clock;
using Ms    = std::chrono::duration<double, std::milli>;

// ─────────────────────────────────────────────
// Statistics helpers
// ─────────────────────────────────────────────
double calc_mean(const std::vector<double>& v) {
    double s = 0.0;
    for (double x : v) s += x;
    return s / (double)v.size();
}

double calc_percentile(std::vector<double> v, double p) {
    std::sort(v.begin(), v.end());
    double idx  = p / 100.0 * (double)(v.size() - 1);
    int    lo   = (int)idx;
    int    hi   = lo + 1 < (int)v.size() ? lo + 1 : lo;
    double frac = idx - lo;
    return v[lo] * (1.0 - frac) + v[hi] * frac;
}

// Quick checksum to verify correctness (sum of first 5 elements)
std::string checksum(const std::vector<double>& A) {
    double s = 0.0;
    int check_n = std::min((long long)5, (long long)A.size());
    for (int i = 0; i < check_n; ++i) s += A[i];
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(6) << "check5sum=" << s;
    return oss.str();
}

// ─────────────────────────────────────────────
// 1. Serial transform
// ─────────────────────────────────────────────
void transform_serial(std::vector<double>& A) {
    for (long long i = 0; i < (long long)A.size(); ++i)
        A[i] = std::sin(A[i]) * 0.5 + 0.25;
}

// ─────────────────────────────────────────────
// 2. OpenMP transform
// ─────────────────────────────────────────────
void transform_openmp(std::vector<double>& A, int nthreads) {
    long long n = (long long)A.size();
#ifdef _OPENMP
    omp_set_num_threads(nthreads);
    #pragma omp parallel for schedule(static)
    for (long long i = 0; i < n; ++i)
        A[i] = std::sin(A[i]) * 0.5 + 0.25;
#else
    for (long long i = 0; i < n; ++i)
        A[i] = std::sin(A[i]) * 0.5 + 0.25;
#endif
}

// ─────────────────────────────────────────────
// 3. std::thread transform
// ─────────────────────────────────────────────
void transform_threads(std::vector<double>& A, int nthreads) {
    long long n = (long long)A.size();
    std::vector<std::thread> workers;
    workers.reserve(nthreads);
    long long chunk = n / nthreads;

    for (int t = 0; t < nthreads; ++t) {
        long long lo = (long long)t * chunk;
        long long hi = (t == nthreads - 1) ? n : lo + chunk;
        workers.emplace_back([&A, lo, hi]() {
            for (long long i = lo; i < hi; ++i)
                A[i] = std::sin(A[i]) * 0.5 + 0.25;
        });
    }
    for (auto& w : workers) w.join();
}

// ─────────────────────────────────────────────
// CSV row
// ─────────────────────────────────────────────
struct Row {
    std::string workload, impl;
    int         threads;
    long long   size;
    int         run_i;
    double      elapsed_ms;
    std::string notes;
};

static std::vector<Row> g_rows;

// Reset array to 1.0 between runs (in-place)
void reset(std::vector<double>& A) {
    std::fill(A.begin(), A.end(), 1.0);
}

void bench(const std::string& workload,
           const std::string& impl,
           int                threads,
           std::vector<double>& A,
           std::function<void()> fn)
{
    // Warm-up
    for (int i = 0; i < WARMUP; ++i) { reset(A); fn(); }

    // Timed runs
    for (int i = 0; i < RUNS; ++i) {
        reset(A);
        auto t0 = Clock::now();
        fn();
        auto t1 = Clock::now();
        double ms = Ms(t1 - t0).count();
        g_rows.push_back({workload, impl, threads, N, i, ms, checksum(A)});
    }
}

// ─────────────────────────────────────────────
// Main
// ─────────────────────────────────────────────
int main() {
    int max_hw = (int)std::thread::hardware_concurrency();
    if (max_hw < 1) max_hw = 4;

    std::cout << "=== Assignment B: Element-wise Transform ===\n"
              << "Transform       : A[i] = sin(A[i]) * 0.5 + 0.25\n"
              << "Hardware threads: " << max_hw << "\n"
              << "Array size      : " << N << " doubles (~"
              << N * 8 / 1024 / 1024 << " MB)\n\n";

    std::cout << "Initialising array...\n";
    std::vector<double> A(N, 1.0);

    // Thread counts
    std::vector<int> tcounts;
    for (int t = 1; t <= max_hw; t *= 2) tcounts.push_back(t);
    if (tcounts.back() != max_hw) tcounts.push_back(max_hw);

    // Serial baseline
    std::cout << "Serial...\n";
    bench("transform", "serial", 1, A, [&]() { transform_serial(A); });

    // OpenMP
    for (int t : tcounts) {
        std::cout << "OpenMP  t=" << t << "\n";
        bench("transform", "openmp", t, A, [&]() { transform_openmp(A, t); });
    }

    // std::thread
    for (int t : tcounts) {
        std::cout << "Threads t=" << t << "\n";
        bench("transform", "threads", t, A, [&]() { transform_threads(A, t); });
    }

    // ── Write CSV ─────────────────────────────
    std::ofstream csv("results_b.csv");
    csv << "workload,impl,threads,size,run_i,elapsed_ms,notes\n";
    for (auto& r : g_rows)
        csv << r.workload << "," << r.impl << "," << r.threads << ","
            << r.size << "," << r.run_i << ","
            << std::fixed << std::setprecision(4) << r.elapsed_ms << ","
            << r.notes << "\n";
    csv.close();
    std::cout << "\nResults saved  ->  results_b.csv\n\n";

    // ── Summary table ─────────────────────────
    double serial_mean = 0.0; int sc = 0;
    for (auto& r : g_rows)
        if (r.impl == "serial") { serial_mean += r.elapsed_ms; ++sc; }
    serial_mean /= sc;

    std::cout << std::left
              << std::setw(10) << "impl"
              << std::setw(10) << "threads"
              << std::setw(12) << "mean_ms"
              << std::setw(12) << "p95_ms"
              << std::setw(10) << "speedup"
              << "efficiency\n"
              << std::string(64, '-') << "\n";

    auto print = [&](const std::string& impl, int threads) {
        std::vector<double> times;
        for (auto& r : g_rows)
            if (r.impl == impl && r.threads == threads)
                times.push_back(r.elapsed_ms);
        if (times.empty()) return;
        double m  = calc_mean(times);
        double p  = calc_percentile(times, 95.0);
        double sp = serial_mean / m;
        double ef = sp / threads * 100.0;
        std::cout << std::left
                  << std::setw(10) << impl
                  << std::setw(10) << threads
                  << std::setw(12) << std::fixed << std::setprecision(3) << m
                  << std::setw(12) << p
                  << std::setw(10) << std::setprecision(3) << sp
                  << std::setprecision(1) << ef << "%\n";
    };

    print("serial", 1);
    for (int t : tcounts) print("openmp",  t);
    for (int t : tcounts) print("threads", t);

    // ── Correctness check ─────────────────────
    std::cout << "\n--- Correctness check ---\n";
    std::cout << "Expected A[0] after transform: "
              << std::fixed << std::setprecision(9)
              << (std::sin(1.0) * 0.5 + 0.25) << "\n";
    std::cout << "Actual   A[0]: " << A[0] << "\n";
    std::cout << (std::abs(A[0] - (std::sin(1.0) * 0.5 + 0.25)) < 1e-12
                  ? "PASS: results match serial\n"
                  : "FAIL: mismatch!\n");

    return 0;
}
