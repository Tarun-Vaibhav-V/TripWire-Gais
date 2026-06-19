/*
 * Copyright (c) 2026 Rishi
 * SPDX-License-Identifier: MIT
 *
 * Buffered Binary Insertion Sort (BBIS)
 *
 * Fixes the core problem with insertion sort: instead of doing
 * O(n) shifts for every out-of-order element, displaced elements
 * are collected in a buffer. When the buffer is full, it is sorted
 * and merged into the sorted prefix in a single O(n) pass.
 *
 * Complexity:
 *   - Buffer size:  k = max(32, sqrt(n))
 *   - Merges:       n/k = sqrt(n) at most
 *   - Each merge:   O(n) work
 *   - Buffer sorts: O(k log k) each
 *   - Total:        O(n * sqrt(n) + n * log(n)) = O(n^1.5)
 *
 * This is a genuine asymptotic improvement over O(n^2) insertion sort.
 *
 * Properties:
 *   - Stable sort (preserves relative order of equal elements)
 *   - Adaptive: O(n) when already sorted
 *   - Extra space: O(sqrt(n))
 *   - Random-access iterators required
 */
#ifndef CPPSORT_DETAIL_BBIS_SORT_H_
#define CPPSORT_DETAIL_BBIS_SORT_H_

////////////////////////////////////////////////////////////
// Headers
////////////////////////////////////////////////////////////
#include <algorithm>
#include <cmath>
#include <functional>
#include <iterator>
#include <utility>
#include <vector>
#include <cpp-sort/utility/as_function.h>
#include <cpp-sort/utility/iter_move.h>
#include "iterator_traits.h"

namespace cppsort::detail
{
    // In-place backward merge of [first, sorted_end) and the array `buffer`.
    // The physical gap in the array perfectly matches buffer.size() 
    // and ends at `cur_next`.
    // Both input ranges must be sorted. Result is completely stable.
    template<typename RandomAccessIterator, typename T,
             typename Compare, typename Projection>
    auto bbis_merge_buffer(RandomAccessIterator first,
                           RandomAccessIterator sorted_end,
                           RandomAccessIterator cur_next,
                           std::vector<T>& buffer,
                           Compare& compare, Projection& projection)
        -> void
    {
        if (buffer.empty()) return;

        using utility::iter_move;
        
        auto p1 = sorted_end;           // End of sorted prefix
        auto p2 = buffer.rbegin();      // Start from end of buffer
        auto out = cur_next;            // End of the merged sequence
        
        // Merge backward securely in-place
        while (p1 != first && p2 != buffer.rend()) {
            // Stability check: if buffer element is strictly less, it must be placed first
            // Meaning the prefix element should be placed LAST (at out).
            if (compare(projection(*p2), projection(*std::prev(p1)))) {
                --out;
                --p1;
                *out = iter_move(p1);
            } else {
                // Otherwise (buffer element >= prefix element), buffer element goes LAST
                // This ensures stable relative order
                --out;
                *out = std::move(*p2);
                ++p2;
            }
        }

        // Flush any remaining buffered elements
        while (p2 != buffer.rend()) {
            --out;
            *out = std::move(*p2);
            ++p2;
        }

        buffer.clear();
    }

    template<typename RandomAccessIterator, typename Compare, typename Projection>
    auto bbis_sort(RandomAccessIterator first, RandomAccessIterator last,
                   Compare compare, Projection projection)
        -> void
    {
        if (first == last) return;

        auto n = std::distance(first, last);
        if (n < 2) return;

        using utility::iter_move;
        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        using value_t = typename std::iterator_traits<RandomAccessIterator>::value_type;

        // Buffer threshold: max(32, sqrt(n))
        auto buf_threshold = std::max(
            static_cast<decltype(n)>(32),
            static_cast<decltype(n)>(std::sqrt(static_cast<double>(n)))
        );

        std::vector<value_t> buffer;
        buffer.reserve(buf_threshold);

        // sorted_end tracks the end of the sorted region in the main array.
        // Elements in [first, sorted_end) are sorted.
        auto sorted_end = std::next(first);

        for (auto cur = std::next(first); cur != last; ++cur) {
            // Check if the current element is ≥ the last sorted element
            // AND strictly greater than the maximum element in the buffer.
            // (If it's equal to a buffered element, it MUST go to the buffer to preserve stability).
            bool in_order;
            if (buffer.empty()) {
                in_order = !comp(proj(*cur), proj(*std::prev(sorted_end)));
            } else {
                in_order = !comp(proj(*cur), proj(*std::prev(sorted_end)))
                        && comp(proj(buffer.back()), proj(*cur));
            }

            if (in_order) {
                // Element is in order: move it to the sorted_end position
                if (sorted_end != cur) {
                    *sorted_end = iter_move(cur);
                }
                ++sorted_end;
            } else {
                // Element is out of order: insert it into the sorted buffer via binary search
                auto tmp = iter_move(cur);
                auto&& key_proj = proj(tmp);

                auto pos = std::upper_bound(buffer.begin(), buffer.end(), key_proj,
                                            [&](const auto& val, const auto& elem) {
                                                return comp(val, proj(elem));
                                            });
                buffer.insert(pos, std::move(tmp));

                // If buffer is full, merge into sorted prefix
                if (static_cast<decltype(n)>(buffer.size()) >= buf_threshold) {
                    auto buf_count = static_cast<decltype(n)>(buffer.size());

                    // Backward merge strictly in-place with 0 extra memory
                    bbis_merge_buffer(first, sorted_end, std::next(cur), buffer, comp, proj);
                    sorted_end += buf_count;
                }
            }
        }

        // Merge any remaining buffered elements at the end
        if (!buffer.empty()) {
            bbis_merge_buffer(first, sorted_end, last, buffer, comp, proj);
        }
    }
}

#endif // CPPSORT_DETAIL_BBIS_SORT_H_
/*
 * Copyright (c) 2026 Rishi
 * SPDX-License-Identifier: MIT
 *
 * Buffered Binary Insertion Sort (BBIS)
 *
 * Fixes the core problem with insertion sort: instead of doing
 * O(n) shifts for every out-of-order element, displaced elements
 * are collected in a buffer. When the buffer is full, it is sorted
 * and merged into the sorted prefix in a single O(n) pass.
 *
 * Complexity:
 *   - Buffer size:  k = max(32, sqrt(n))
 *   - Merges:       n/k = sqrt(n) at most
 *   - Each merge:   O(n) work
 *   - Buffer sorts: O(k log k) each
 *   - Total:        O(n * sqrt(n) + n * log(n)) = O(n^1.5)
 *
 * This is a genuine asymptotic improvement over O(n^2) insertion sort.
 *
 * Properties:
 *   - Stable sort (preserves relative order of equal elements)
 *   - Adaptive: O(n) when already sorted
 *   - Extra space: O(sqrt(n))
 *   - Random-access iterators required
 */
#ifndef CPPSORT_DETAIL_BBIS_SORT_H_
#define CPPSORT_DETAIL_BBIS_SORT_H_

////////////////////////////////////////////////////////////
// Headers
////////////////////////////////////////////////////////////
#include <algorithm>
#include <cmath>
#include <functional>
#include <iterator>
#include <utility>
#include <vector>
#include <cpp-sort/utility/as_function.h>
#include <cpp-sort/utility/iter_move.h>
#include "iterator_traits.h"

namespace cppsort::detail
{
    // In-place backward merge of [first, sorted_end) and the array `buffer`.
    // The physical gap in the array perfectly matches buffer.size() 
    // and ends at `cur_next`.
    // Both input ranges must be sorted. Result is completely stable.
    template<typename RandomAccessIterator, typename T,
             typename Compare, typename Projection>
    auto bbis_merge_buffer(RandomAccessIterator first,
                           RandomAccessIterator sorted_end,
                           RandomAccessIterator cur_next,
                           std::vector<T>& buffer,
                           Compare& compare, Projection& projection)
        -> void
    {
        if (buffer.empty()) return;

        using utility::iter_move;
        
        auto p1 = sorted_end;           // End of sorted prefix
        auto p2 = buffer.rbegin();      // Start from end of buffer
        auto out = cur_next;            // End of the merged sequence
        
        // Merge backward securely in-place
        while (p1 != first && p2 != buffer.rend()) {
            // Stability check: if buffer element is strictly less, it must be placed first
            // Meaning the prefix element should be placed LAST (at out).
            if (compare(projection(*p2), projection(*std::prev(p1)))) {
                --out;
                --p1;
                *out = iter_move(p1);
            } else {
                // Otherwise (buffer element >= prefix element), buffer element goes LAST
                // This ensures stable relative order
                --out;
                *out = std::move(*p2);
                ++p2;
            }
        }

        // Flush any remaining buffered elements
        while (p2 != buffer.rend()) {
            --out;
            *out = std::move(*p2);
            ++p2;
        }

        buffer.clear();
    }

    template<typename RandomAccessIterator, typename Compare, typename Projection>
    auto bbis_sort(RandomAccessIterator first, RandomAccessIterator last,
                   Compare compare, Projection projection)
        -> void
    {
        if (first == last) return;

        auto n = std::distance(first, last);
        if (n < 2) return;

        using utility::iter_move;
        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        using value_t = typename std::iterator_traits<RandomAccessIterator>::value_type;

        // Buffer threshold: max(32, sqrt(n))
        auto buf_threshold = std::max(
            static_cast<decltype(n)>(32),
            static_cast<decltype(n)>(std::sqrt(static_cast<double>(n)))
        );

        std::vector<value_t> buffer;
        buffer.reserve(buf_threshold);

        // sorted_end tracks the end of the sorted region in the main array.
        // Elements in [first, sorted_end) are sorted.
        auto sorted_end = std::next(first);

        for (auto cur = std::next(first); cur != last; ++cur) {
            // Check if the current element is ≥ the last sorted element
            // AND strictly greater than the maximum element in the buffer.
            // (If it's equal to a buffered element, it MUST go to the buffer to preserve stability).
            bool in_order;
            if (buffer.empty()) {
                in_order = !comp(proj(*cur), proj(*std::prev(sorted_end)));
            } else {
                in_order = !comp(proj(*cur), proj(*std::prev(sorted_end)))
                        && comp(proj(buffer.back()), proj(*cur));
            }

            if (in_order) {
                // Element is in order: move it to the sorted_end position
                if (sorted_end != cur) {
                    *sorted_end = iter_move(cur);
                }
                ++sorted_end;
            } else {
                // Element is out of order: insert it into the sorted buffer via binary search
                auto tmp = iter_move(cur);
                auto&& key_proj = proj(tmp);

                auto pos = std::upper_bound(buffer.begin(), buffer.end(), key_proj,
                                            [&](const auto& val, const auto& elem) {
                                                return comp(val, proj(elem));
                                            });
                buffer.insert(pos, std::move(tmp));

                // If buffer is full, merge into sorted prefix
                if (static_cast<decltype(n)>(buffer.size()) >= buf_threshold) {
                    auto buf_count = static_cast<decltype(n)>(buffer.size());

                    // Backward merge strictly in-place with 0 extra memory
                    bbis_merge_buffer(first, sorted_end, std::next(cur), buffer, comp, proj);
                    sorted_end += buf_count;
                }
            }
        }

        // Merge any remaining buffered elements at the end
        if (!buffer.empty()) {
            bbis_merge_buffer(first, sorted_end, last, buffer, comp, proj);
        }
    }
}

#endif // CPPSORT_DETAIL_BBIS_SORT_H_