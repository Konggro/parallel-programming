#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <numeric>
#include <string>
#include <thread>
#include <vector>
#include <omp.h>

using clock_type = std::chrono::steady_clock;

struct RunRecord {
    std::string workload;
    std::string impl;
    unsigned threads;
    std::size_t size;
    int run_i;
    double elapsed_ms;
    std::string notes;
};

double transform_serial(std::vector<double>& A) {
    std::fill(A.begin(), A.end(), 1.0);
    auto start = clock_type::now();
    double* p = A.data();
    double* end = p + A.size();
    for (; p < end; ++p) {
        *p = std::sin(*p) * 0.5 + 0.25;
    }
    auto stop = clock_type::now();
    return std::chrono::duration<double, std::milli>(stop - start).count();
}

double transform_openmp(std::vector<double>& A, unsigned threads) {
    std::fill(A.begin(), A.end(), 1.0);
    omp_set_num_threads(static_cast<int>(threads));
    auto start = clock_type::now();
    #pragma omp parallel for schedule(static)
    for (std::size_t i = 0; i < A.size(); ++i) {
        A[i] = std::sin(A[i]) * 0.5 + 0.25;
    }
    auto stop = clock_type::now();
    return std::chrono::duration<double, std::milli>(stop - start).count();
}

double transform_std_thread(std::vector<double>& A, unsigned threads) {
    std::fill(A.begin(), A.end(), 1.0);
    std::vector<std::thread> pool;
    pool.reserve(threads);

    auto start = clock_type::now();

    auto worker = [&](unsigned tid) {
        std::size_t chunk = A.size() / threads;
        std::size_t begin = tid * chunk;
        std::size_t end = (tid == threads - 1) ? A.size() : begin + chunk;
        double* p = A.data() + begin;
        double* finish = A.data() + end;
        for (; p < finish; ++p) {
            *p = std::sin(*p) * 0.5 + 0.25;
        }
    };

    for (unsigned t = 0; t < threads; ++t) pool.emplace_back(worker, t);
    for (auto& th : pool) th.join();

    auto stop = clock_type::now();
    return std::chrono::duration<double, std::milli>(stop - start).count();
}

double checksum(const std::vector<double>& A) {
    return std::accumulate(A.begin(), A.end(), 0.0);
}

double percentile(const std::vector<double>& v, double p) {
    if (v.empty()) return 0.0;
    std::vector<double> sorted = v;
    std::sort(sorted.begin(), sorted.end());
    double idx = p * (sorted.size() - 1);
    std::size_t lo = static_cast<std::size_t>(std::floor(idx));
    std::size_t hi = static_cast<std::size_t>(std::ceil(idx));
    double frac = idx - lo;
    return sorted[lo] + (sorted[hi] - sorted[lo]) * frac;
}

int main(int argc, char** argv)
{
    const std::size_t N = 80'000'000; // 80 million
    const int warmups = 3;
    const int runs = 10;
    const std::string workload = "transform";

    std::vector<double> A(N, 1.0);
    std::vector<RunRecord> records;
    records.reserve(3 * runs * 8); // rough guess

    // Threads list: 1,2,4,8,... up to hardware_concurrency (inclusive)
    unsigned max_hw = std::max(1u, std::thread::hardware_concurrency());
    std::vector<unsigned> thread_list;
    for (unsigned t = 1; t <= max_hw; t <<= 1) thread_list.push_back(t);
    if (thread_list.back() != max_hw) thread_list.push_back(max_hw);

    // Baseline checksum from serial (to ensure parallel matches)
    transform_serial(A);
    double baseline = checksum(A);

    auto run_config = [&](const std::string& impl, unsigned threads, auto&& fn) {
        // warm-up
        for (int i = 0; i < warmups; ++i) fn();
        // measured runs
        std::vector<double> times;
        times.reserve(runs);
        for (int i = 0; i < runs; ++i) {
            double ms = fn();
            double cs = checksum(A);
            std::string note = (std::abs(cs - baseline) < 1e-6) ? "ok" : "mismatch";
            times.push_back(ms);
            records.push_back({workload, impl, threads, N, i, ms, "res=" + std::to_string(cs) + "|" + note});
        }
        double mean = std::accumulate(times.begin(), times.end(), 0.0) / times.size();
        double p95 = percentile(times, 0.95);
        std::printf("%s threads=%u mean=%.2f ms p95=%.2f ms\n", impl.c_str(), threads, mean, p95);
    };

    run_config("serial", 1, [&] { return transform_serial(A); });
    for (unsigned t : thread_list) {
        run_config("openmp", t, [&] { return transform_openmp(A, t); });
    }
    for (unsigned t : thread_list) {
        run_config("std_thread", t, [&] { return transform_std_thread(A, t); });
    }

    std::ofstream ofs("results.csv");
    ofs << "workload,impl,threads,size,run_i,elapsed_ms,notes\n";
    ofs << std::fixed << std::setprecision(3);
    for (const auto& r : records) {
        ofs << r.workload << ','
            << r.impl << ','
            << r.threads << ','
            << r.size << ','
            << r.run_i << ','
            << std::setprecision(3) << r.elapsed_ms << ','
            << r.notes << '\n';
    }

    std::printf("Wrote results.csv with %zu rows\n", records.size());
    return 0;
}