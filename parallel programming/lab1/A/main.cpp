#include <iostream>
#include <vector>
#include <chrono>
#include <thread>
#include <omp.h>
#include <iomanip>

const size_t ARRAY_SIZE = 80000000 ;

double sequential_sum(const std::vector<double>& arr) {
    double sum = 0.0
    for (size_t i = 0; i < arr.size(); ++i) { 
        sum += arr[i];
    }
    return sum;
}

double openmp_sum(const std::vector<double>& arr) {
    double sum = 0.0;
    #pragma omp parallel for reduction(+:sum) // dawalt bolgoniig thread huwaagaad threaduudin niilberuudig nemne
    for (size_t i = 0; i < arr.size(); ++i) {
        sum += arr[i];
    }
    return sum;
}
// tuslah funkts 
void partial_sum(const std::vector<double>& arr, size_t start, size_t end, double & result) {
    double local_sum = 0.0;
    for (size_t i = start; i < end; ++i) {
        local_sum += arr[i];
    }
    result += local_sum;
}

double threaded_sum(const std::vector<double>& arr) {
    unsigned int num_threads = std::thread::hardware_concurrency(); //tsumiin toog awna 
    if (num_threads== 0) num_threads = 4; //tsum bhq bol 4 thread ashiglana
    
    std::vector<std::thread> threads; //threaduudin vector
    std::vector<double> partial_sums(num_threads, 0.0); //threaduudin niilberuudig nemne

    size_t chunk_size = arr.size() / num_threads; //1 threaded noogdoh elemt too

// thread uusgej ajulah 
    for(unsigned int i = 0; i < num_threads; ++i) {
        size_t start = i * chunk_size;
        size_t end = (i == num_threads - 1) ? arr.size() : (i+1) * chunk_size;
        threads.emplace_back(partial_sum, std::cref(arr), start, end, std::ref(partial_sums[i])); }
//threadud duushig huleeh 
    for (auto& t :threads) {
        t.join();
    }

    double total_sum = 0.0;
    for (double s :partial_sums) {
        total_sum += s;
    }

    return total_sum;
}

// tsag hemjih helper funkts
template <typename Func>
double measure_time(Func func, const std::vector<double>& arr) {