// Sequential sum of 80M doubles initialized to 1.0
#include <cstdio>
#include <vector>
#include <chrono>

int main(int /*argc*/, char** /*argv*/) {
    const std::size_t N = 80'000'000;
    std::vector<double> data(N, 1.0);

    auto start = std::chrono::high_resolution_clock::now();

    // Pointer-based loop is a bit leaner than range-for here.
    double sum = 0.0;
    const double* p = data.data();
    const double* end = p + data.size();
    for (; p < end; ++p) sum += *p;

    auto stop = std::chrono::high_resolution_clock::now();
    double ms = std::chrono::duration<double, std::milli>(stop - start).count();

    std::printf("Sequential: result=%f, time=%.2f ms\n", sum, ms);
    return 0;
}
