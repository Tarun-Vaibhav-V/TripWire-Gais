#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <ctime>
#include <fstream>
#include <iostream>
#include <numeric>
#include <vector>

// Direct implementation test
#include <vector>
#include <numeric>
#include <algorithm>

namespace cppsort::detail
{
    inline void gais_split_sort(std::vector<int>& arr)
    {
        size_t n = arr.size();
        if (n <= 1) return;

        ////////////////////////////////////////////////////////
        // 🔹 PHASE 1: Lazy insertion + anomaly detection

        size_t threshold = static_cast<size_t>(n * 0.33);
        size_t anomaly_count = 0;
        size_t split_index = n;

        for (size_t i = 1; i < n; ++i)
        {
            int key = arr[i];

            if (key < arr[i - 1])
            {
                anomaly_count++;

                if (anomaly_count > threshold)
                {
                    split_index = i;
                    break;
                }
            }

            long long j = i - 1;
            while (j >= 0 && arr[j] > key)
            {
                arr[j + 1] = arr[j];
                --j;
            }
            arr[j + 1] = key;
        }

        // Early exit if mostly sorted
        if (split_index == n)
            return;

        ////////////////////////////////////////////////////////
        // 🔹 PHASE 2: Global average

        long long sum = std::accumulate(arr.begin(), arr.end(), 0LL);
        int avg = static_cast<int>(sum / n);

        ////////////////////////////////////////////////////////
        // 🔹 PHASE 3: Split into domains

        std::vector<int> lower;
        std::vector<int> upper;

        lower.reserve(n / 2 + 1);
        upper.reserve(n / 2 + 1);

        for (const auto& val : arr)
        {
            if (val < avg)
                lower.push_back(val);
            else
                upper.push_back(val);
        }

        ////////////////////////////////////////////////////////
        // 🔹 PHASE 4: Sort both domains (sequential for safety)

        for (size_t i = 1; i < lower.size(); ++i)
        {
            int key = lower[i];
            long long j = i - 1;

            while (j >= 0 && lower[j] > key)
            {
                lower[j + 1] = lower[j];
                --j;
            }
            lower[j + 1] = key;
        }

        for (size_t i = 1; i < upper.size(); ++i)
        {
            int key = upper[i];
            long long j = i - 1;

            while (j >= 0 && upper[j] > key)
            {
                upper[j + 1] = upper[j];
                --j;
            }
            upper[j + 1] = key;
        }

        ////////////////////////////////////////////////////////
        // 🔹 PHASE 5: Merge back

        std::copy(lower.begin(), lower.end(), arr.begin());
        std::copy(upper.begin(), upper.end(),
                  arr.begin() + lower.size());
    }
}

using namespace std::chrono_literals;

using clock_type = std::conditional_t<
    std::chrono::high_resolution_clock::is_steady,
    std::chrono::high_resolution_clock,
    std::chrono::steady_clock
>;

// Maximum time to let the benchmark run
auto max_run_time = 5s;
std::size_t max_runs_per_size = 300;
std::uint_fast32_t seed = std::time(nullptr);

// Simple random distribution
class RandomDist {
public:
    void operator()(int* begin, size_t n) {
        for (size_t i = 0; i < n; ++i) {
            begin[i] = rand() % 10000;
        }
    }
};

// Sorted distribution
class AscendingDist {
public:
    void operator()(int* begin, size_t n) {
        for (size_t i = 0; i < n; ++i) {
            begin[i] = i;
        }
    }
};

// Descending distribution
class DescendingDist {
public:
    void operator()(int* begin, size_t n) {
        for (size_t i = 0; i < n; ++i) {
            begin[i] = n - i;
        }
    }
};

template<typename Dist>
auto benchmark_size(size_t size, Dist dist) -> std::uint64_t {
    std::vector<std::uint64_t> timings;
    
    auto total_start = clock_type::now();
    auto total_end = clock_type::now();
    
    while ((total_end - total_start) < max_run_time && timings.size() < max_runs_per_size) {
        std::vector<int> arr(size);
        dist(arr.data(), size);
        
        auto start = clock_type::now();
        cppsort::detail::gais_split_sort(arr);
        auto end = clock_type::now();
        
        // Verify correctness
        assert(std::is_sorted(arr.begin(), arr.end()));
        
        auto elapsed_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
        timings.push_back(elapsed_ns / size);
        
        total_end = clock_type::now();
    }
    
    // Return median
    std::nth_element(timings.begin(), timings.begin() + timings.size() / 2, timings.end());
    return timings[timings.size() / 2];
}

int main()
{
    std::cout << "===========================================\n";
    std::cout << "    TRIPWIRE SORTER BENCHMARK\n";
    std::cout << "===========================================\n";
    std::cout << "SEED: " << seed << "\n\n";
    
    srand(seed);
    
    // Test sizes
    std::vector<size_t> sizes = {1, 2, 3, 4, 5, 10, 50, 100, 500, 1000, 5000, 10000};
    
    // Test with Random distribution
    std::cout << "Random Distribution:\n";
    std::cout << "Size\tTime (ns/element)\n";
    std::cout << "----\t-----------------\n";
    for (size_t s : sizes) {
        auto time = benchmark_size(s, RandomDist{});
        std::cout << s << "\t" << time << "\n";
    }
    
    // Test with Ascending distribution
    std::cout << "\nAscending Distribution:\n";
    std::cout << "Size\tTime (ns/element)\n";
    std::cout << "----\t-----------------\n";
    for (size_t s : sizes) {
        auto time = benchmark_size(s, AscendingDist{});
        std::cout << s << "\t" << time << "\n";
    }
    
    // Test with Descending distribution
    std::cout << "\nDescending Distribution:\n";
    std::cout << "Size\tTime (ns/element)\n";
    std::cout << "----\t-----------------\n";
    for (size_t s : sizes) {
        auto time = benchmark_size(s, DescendingDist{});
        std::cout << s << "\t" << time << "\n";
    }
    
    std::cout << "\n===========================================\n";
    std::cout << "Benchmark complete!\n";
    std::cout << "===========================================\n";
    
    return 0;
}
