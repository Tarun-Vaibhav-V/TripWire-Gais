#ifndef CPPSORT_DETAIL_GAIS_SPLIT_H_
#define CPPSORT_DETAIL_GAIS_SPLIT_H_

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
        // PHASE 1: Lazy insertion + anomaly detection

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
        // PHASE 2: Global average

        long long sum = std::accumulate(arr.begin(), arr.end(), 0LL);
        int avg = static_cast<int>(sum / n);

        ////////////////////////////////////////////////////////
        // PHASE 3: Split into domains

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
        // PHASE 4: Sort both domains (sequential for safety)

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
        // PHASE 5: Merge back

        std::copy(lower.begin(), lower.end(), arr.begin());
        std::copy(upper.begin(), upper.end(),
                  arr.begin() + lower.size());
    }
}

#endif
