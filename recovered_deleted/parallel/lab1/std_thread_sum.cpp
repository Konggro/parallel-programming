// std::thread sum of 80M doubles initialized to 1.0
#include <cstdio>
#include <vector>
#include <thread>
#include <numeric>
#include <chrono>

int main(int /*argc*/, char** /*argv*/) {
    const std::size_t N = 80'000'000;
    std::vector<double> data(N, 1.0);

    unsigned int nthreads = std::thread::hardware_concurrency();
    if (nthreads == 0) nthreads = 4; // fallback

    auto start = std::chrono::high_resolution_clock::now();

    std::vector<std::thread> threads;
    std::vector<double> partial(nthreads, 0.0);
    threads.reserve(nthreads);

    auto worker = [&](unsigned int tid) {
        std::size_t chunk = N / nthreads;
        std::size_t begin = tid * chunk;
        std::size_t end = (tid == nthreads - 1) ? N : begin + chunk;

        double local = 0.0;
        const double* p = data.data() + begin;
        const double* finish = data.data() + end;
        for (; p < finish; ++p) local += *p;
        partial[tid] = local;
    };

    for (unsigned int t = 0; t < nthreads; ++t) {
        threads.emplace_back(worker, t);
    }
    for (auto& th : threads) th.join();

    double sum = std::accumulate(partial.begin(), partial.end(), 0.0);

    auto stop = std::chrono::high_resolution_clock::now();
    double ms = std::chrono::duration<double, std::milli>(stop - start).count();

    std::printf("std::thread: result=%f, time=%.2f ms, threads=%u\n",
                sum, ms, nthreads);
    return 0;
}
