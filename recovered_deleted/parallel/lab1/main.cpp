/*
 * ПАРАЛЛЕЛ ПРОГРАМЧЛАЛ - ЭЛЕМЕНТ ХУВИРГАЛТ
 * 80 сая double элемент бүхий массивын элемент бүр дээр:
 *   A[i] = sin(A[i]) * 0.5 + 0.25
 * хувиргалтыг 3 өөр аргаар гүйцэтгэж хурдыг харьцуулна:
 *   1. Цуваа (Sequential)
 *   2. OpenMP
 *   3. std::thread
 */

 #include <iostream>
 #include <vector>
 #include <thread>
 #include <omp.h>
 #include <chrono>
 #include <fstream>
 #include <iomanip>
#include <cmath>
 
 // ── Тогтмол утгууд ─────────────────────────────────────────
 const int N = 80'000'000; // Массивын хэмжээ: 80 сая элемент
 
 // ══════════════════════════════════════════════════════════════
// АРГА 1: ЦУВАА (SEQUENTIAL) - ХУВИРГАЛТ
 // ══════════════════════════════════════════════════════════════
 /*
 * Энэ функц нэг цөм дээр ганцаараа ажиллана.
 * Элемент бүр дээр A[i] = sin(A[i]) * 0.5 + 0.25 хийнэ.
  */
void sequential_transform(std::vector<double>& A) {
     for (int i = 0; i < N; i++) {
        A[i] = std::sin(A[i]) * 0.5 + 0.25;
     }
 }
 
 // ══════════════════════════════════════════════════════════════
// АРГА 2: OpenMP - ХУВИРГАЛТ
 // ══════════════════════════════════════════════════════════════
 /*
  * OpenMP компиляторын түвшний параллел систем.
 * #pragma omp parallel for гэсэн зааврыг тавихад
  * компилятор автоматаар давталтыг CPU цөмүүдэд хуваана.
  */
void openmp_transform(std::vector<double>& A) {
    #pragma omp parallel for
     for (int i = 0; i < N; i++) {
        A[i] = std::sin(A[i]) * 0.5 + 0.25;
     }
 }
 
 // ══════════════════════════════════════════════════════════════
// АРГА 3: std::thread (ГАРААР THREAD УДИРДАХ) - ХУВИРГАЛТ
 // ══════════════════════════════════════════════════════════════
 /*
  * OpenMP-тэй ижил зарчим, гэхдээ бид өөрсдөө:
  *   1. Хэдэн thread үүсгэхээ шийднэ
  *   2. Массивыг хэрхэн хуваахаа тодорхойлно
  *   3. Thread бүрийг өөрөө эхлүүлж, дуусахыг хүлээнэ
 *   4. Thread бүр өөрийн хариуцсан хэсэгт хувиргалт хийнэ
  */
void thread_transform(std::vector<double>& A, int num_threads) {
     std::vector<std::thread> threads;
     int chunk = N / num_threads;
 
     for (int t = 0; t < num_threads; t++) {
         int start = t * chunk;
         int end = (t == num_threads - 1) ? N : start + chunk;
 
        threads.emplace_back([&A, start, end]() {
             for (int i = start; i < end; i++) {
                A[i] = std::sin(A[i]) * 0.5 + 0.25;
             }
         });
     }
 
     for (auto& th : threads) {
        th.join();
     }
}

double checksum(const std::vector<double>& A) {
    double sum = 0.0;
    for (double value : A) {
        sum += value;
    }
    return sum;
 }
 
 // ══════════════════════════════════════════════════════════════
 // ХУГАЦАА ХЭМЖИХ ТУСЛАМЖИЙН ФУНКЦ
 // ══════════════════════════════════════════════════════════════
 /*
  * std::chrono::steady_clock → наносекундын нарийвчлалтай цаг
  * Хоёр цэгийн хооронд өнгөрсөн хугацааг миллисекундаар буцаана
  */
 using Clock = std::chrono::steady_clock;
 
 double elapsed_ms(Clock::time_point start, Clock::time_point end) {
     return std::chrono::duration<double, std::milli>(end - start).count();
 }
 
 // ══════════════════════════════════════════════════════════════
 // ҮНДСЭН ФУНКЦ
 // ══════════════════════════════════════════════════════════════
 int main() {
     int num_threads = std::thread::hardware_concurrency();
    if (num_threads <= 0) {
        num_threads = 4;
    }
 
     std::cout << "╔══════════════════════════════════════════╗\n";
    std::cout << "║   ПАРАЛЛЕЛ ЭЛЕМЕНТ ХУВИРГАЛТ (SIN)      ║\n";
     std::cout << "╚══════════════════════════════════════════╝\n\n";
     std::cout << "Массивын хэмжээ: " << N << " элемент\n";
     std::cout << "CPU цөмийн тоо:  " << num_threads << "\n\n";
    std::cout << "Хувиргалт: A[i] = sin(A[i]) * 0.5 + 0.25\n\n";
 
    std::cout << "Анхны массив үүсгэж байна (640MB)...\n";
    std::vector<double> A0(N, 1.0);
    std::vector<double> A_seq = A0;
    std::vector<double> A_omp = A0;
    std::vector<double> A_thr = A0;
     std::cout << "Бэлэн!\n\n";
 
     Clock::time_point t_start, t_end;
     double seq_ms, omp_ms, thr_ms;
    double c1, c2, c3;
 
    std::cout << "[ 1/3 ] Цуваа аргаар хувиргаж байна...\n";
     t_start = Clock::now();
    sequential_transform(A_seq);
     t_end = Clock::now();
     seq_ms = elapsed_ms(t_start, t_end);
    c1 = checksum(A_seq);
    std::cout << "  Checksum: " << std::fixed << c1 << "\n";
     std::cout << "  Хугацаа : " << std::setprecision(2) << seq_ms << " ms\n\n";
 
    std::cout << "[ 2/3 ] OpenMP аргаар хувиргаж байна...\n";
     t_start = Clock::now();
    openmp_transform(A_omp);
     t_end = Clock::now();
     omp_ms = elapsed_ms(t_start, t_end);
    c2 = checksum(A_omp);
    std::cout << "  Checksum: " << std::fixed << c2 << "\n";
     std::cout << "  Хугацаа : " << std::setprecision(2) << omp_ms << " ms\n";
     std::cout << "  Speedup  : " << std::setprecision(2) << seq_ms / omp_ms << "x хурдан\n\n";
 
    std::cout << "[ 3/3 ] std::thread аргаар хувиргаж байна...\n";
     t_start = Clock::now();
    thread_transform(A_thr, num_threads);
     t_end = Clock::now();
     thr_ms = elapsed_ms(t_start, t_end);
    c3 = checksum(A_thr);
    std::cout << "  Checksum: " << std::fixed << c3 << "\n";
     std::cout << "  Хугацаа : " << std::setprecision(2) << thr_ms << " ms\n";
     std::cout << "  Speedup  : " << std::setprecision(2) << seq_ms / thr_ms << "x хурдан\n\n";
 
     std::cout << "╔══════════════════════════════════════════════════╗\n";
     std::cout << "║                   ХУРААНГУЙ                     ║\n";
     std::cout << "╠══════════════════════════════════════════════════╣\n";
     std::cout << "║  Арга         │  Хугацаа    │  Speedup           ║\n";
     std::cout << "╠══════════════════════════════════════════════════╣\n";
     std::cout << "║  Цуваа        │  " << std::setw(8) << std::setprecision(1) << seq_ms << " ms │  1.00x             ║\n";
     std::cout << "║  OpenMP       │  " << std::setw(8) << omp_ms << " ms │  " << std::setw(5) << std::setprecision(2) << seq_ms/omp_ms << "x             ║\n";
     std::cout << "║  std::thread  │  " << std::setw(8) << thr_ms << " ms │  " << std::setw(5) << seq_ms/thr_ms << "x             ║\n";
     std::cout << "╚══════════════════════════════════════════════════╝\n\n";
 
    std::cout << "Checksum харьцуулалт:\n";
    std::cout << "  Sequential : " << c1 << "\n";
    std::cout << "  OpenMP     : " << c2 << "\n";
    std::cout << "  std::thread: " << c3 << "\n\n";

     std::ofstream csv("results.csv");
    csv << "method,time_ms,speedup,checksum\n";
    csv << "Sequential (Цуваа)," << seq_ms << ",1.0," << c1 << "\n";
    csv << "OpenMP,"             << omp_ms << "," << seq_ms / omp_ms << "," << c2 << "\n";
    csv << "std::thread,"        << thr_ms << "," << seq_ms / thr_ms << "," << c3 << "\n";
     csv.close();
    std::cout << "results.csv файлд хадгаллаа.\n";
 
     return 0;
 }