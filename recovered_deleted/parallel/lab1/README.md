## Lab 1 — Summation Benchmarks

Three small programs sum an 80,000,000-element `double` array of 1.0:
- `sequential_sum.cpp`: single-threaded baseline.
- `openmp_sum.cpp`: OpenMP `parallel for` + reduction.
- `std_thread_sum.cpp`: manual block partitioning with `std::thread`.
- `lab1.cpp`: runs all three approaches in one executable for quick comparison.

### Prerequisites
- C++17 compiler.
- For OpenMP with Apple clang: Homebrew `libomp` (usually in `/usr/local/opt/libomp` or `/opt/homebrew/opt/libomp`).
- For OpenMP with GCC: Homebrew GCC (e.g., `g++-13`, `g++-14`) which already includes OpenMP.

### Build with Apple clang + Homebrew libomp
Run from `lab1/`:
```bash
clang++ -std=c++17 sequential_sum.cpp -o sequential_sum

clang++ -std=c++17 -Xpreprocessor -fopenmp openmp_sum.cpp \
  -I/usr/local/opt/libomp/include \
  -L/usr/local/opt/libomp/lib -lomp \
  -o openmp_sum

clang++ -std=c++17 std_thread_sum.cpp -o std_thread_sum

# unified runner
clang++ -std=c++17 -Xpreprocessor -fopenmp lab1.cpp \
  -I/usr/local/opt/libomp/include \
  -L/usr/local/opt/libomp/lib -lomp \
  -o lab1
```
If your Homebrew prefix is `/opt/homebrew`, swap the include/lib paths accordingly.

### Build with Homebrew GCC (OpenMP built-in)
```bash
g++-<version> -std=c++17 -fopenmp openmp_sum.cpp -o openmp_sum
g++-<version> -std=c++17 sequential_sum.cpp -o sequential_sum
g++-<version> -std=c++17 std_thread_sum.cpp -o std_thread_sum
g++-<version> -std=c++17 -fopenmp lab1.cpp -o lab1
```
Replace `<version>` with the installed GCC version (e.g., `g++-13`).

### Run
```bash
./sequential_sum
OMP_NUM_THREADS=4 ./openmp_sum   # set threads as desired
./std_thread_sum
OMP_NUM_THREADS=4 ./lab1         # unified runner prints all three

Current workload: fills 80M doubles with 1.0, then applies the transform
`A[i] = sin(A[i]) * 0.5 + 0.25` in three ways (sequential, OpenMP, std::thread),
printing a checksum and elapsed time for each. Checksums are now computed
deterministically (single-thread accumulate after each transform) so all three
variants report the same checksum; only timings should differ.
```

### Notes
- All programs print the sum and elapsed time in milliseconds.
- OpenMP scheduling is static; adjust `OMP_NUM_THREADS` to compare scaling.


cd /Users/macbook/parallel/lab1 && clang++ -std=c++17 -Xpreprocessor -fopenmp lab1.cpp -I/usr/local/opt/libomp/include -L/usr/local/opt/libomp/lib -lomp -o lab1



clang++ -std=c++17 -Xpreprocessor -fopenmp lab1.cpp \
  -I/usr/local/opt/libomp/include \
  -L/usr/local/opt/libomp/lib -lomp \
  -o lab1

OMP_NUM_THREADS=4 ./lab1


