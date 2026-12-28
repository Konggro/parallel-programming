// OpenMP sum of 80M doubles initialized to 1.0
#include <cstdio>
#include <vector>
#include <chrono>
#include <omp.h>

int main(int /*argc*/, char** /*argv*/) {
    const std::size_t N = 80'000'000;
    std::vector<double> data(N, 1.0);

    // Let OMP_NUM_THREADS control threads; otherwise OpenMP picks a default.
    auto start = std::chrono::high_resolution_clock::now();

    double sum = 0.0;
    #pragma omp parallel for reduction(+:sum) schedule(static)
    for (std::size_t i = 0; i < data.size(); ++i) {
        sum += data[i];
    }

    auto stop = std::chrono::high_resolution_clock::now();
    double ms = std::chrono::duration<double, std::milli>(stop - start).count();

    std::printf("OpenMP: result=%f, time=%.2f ms, threads=%d\n",
                sum, ms, omp_get_max_threads());
    return 0;
}
