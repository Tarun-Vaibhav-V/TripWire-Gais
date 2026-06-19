#ifndef CPPSORT_DETAIL_EXPERIMENTAL_SORTS_H_
#define CPPSORT_DETAIL_EXPERIMENTAL_SORTS_H_

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <deque>
#include <iterator>
#include <type_traits>
#include <utility>
#include <vector>
#include <cpp-sort/utility/as_function.h>
#include <cpp-sort/utility/iter_move.h>

namespace cppsort::detail
{
    template<typename BidirectionalIterator, typename Compare, typename Projection>
    auto binary_insertion_sort(BidirectionalIterator first, BidirectionalIterator last,
                               Compare compare, Projection projection)
        -> void
    {
        if (first == last) return;

        using utility::iter_move;
        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        for (auto cur = std::next(first); cur != last; ++cur) {
            auto prev = std::prev(cur);
            if (!comp(proj(*cur), proj(*prev))) {
                continue;
            }

            auto tmp = iter_move(cur);
            auto&& tmp_proj = proj(tmp);
            auto pos = std::upper_bound(first, cur, tmp_proj,
                                        [&](const auto& lhs, const auto& rhs) {
                                            return comp(lhs, proj(rhs));
                                        });

            std::move_backward(pos, cur, std::next(cur));
            *pos = std::move(tmp);
        }
    }

    template<typename BidirectionalIterator, typename Compare, typename Projection>
    auto fast_insertion_sort(BidirectionalIterator first, BidirectionalIterator last,
                             Compare compare, Projection projection)
        -> void
    {
        if (first == last) return;

        using utility::iter_move;
        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        for (auto cur = std::next(first); cur != last; ++cur) {
            auto prev = std::prev(cur);
            if (!comp(proj(*cur), proj(*prev))) {
                continue;
            }

            auto tmp = iter_move(cur);
            auto&& tmp_proj = proj(tmp);

            auto pos = std::upper_bound(first, cur, tmp_proj,
                                        [&](const auto& lhs, const auto& rhs) {
                                            return comp(lhs, proj(rhs));
                                        });
            std::move_backward(pos, cur, std::next(cur));
            *pos = std::move(tmp);
        }
    }

    template<typename BidirectionalIterator, typename Compare, typename Projection>
    auto enhanced_insertion_sort_threshold_swapping(BidirectionalIterator first,
                                                     BidirectionalIterator last,
                                                     Compare compare,
                                                     Projection projection,
                                                     std::size_t threshold=8u)
        -> void
    {
        if (first == last) return;

        using utility::iter_move;
        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        for (auto cur = std::next(first); cur != last; ++cur) {
            auto prev = std::prev(cur);
            if (!comp(proj(*cur), proj(*prev))) {
                continue;
            }

            auto pos = std::upper_bound(first, cur, proj(*cur),
                                        [&](const auto& lhs, const auto& rhs) {
                                            return comp(lhs, proj(rhs));
                                        });

            auto distance = static_cast<std::size_t>(std::distance(pos, cur));
            if (distance <= threshold) {
                auto sift = cur;
                while (sift != pos) {
                    std::iter_swap(std::prev(sift), sift);
                    --sift;
                }
            } else {
                auto tmp = iter_move(cur);
                std::move_backward(pos, cur, std::next(cur));
                *pos = std::move(tmp);
            }
        }
    }

    template<typename BidirectionalIterator, typename Compare, typename Projection>
    auto adaptive_insertion_sort_2way_expansion(BidirectionalIterator first,
                                                 BidirectionalIterator last,
                                                 Compare compare,
                                                 Projection projection)
        -> void
    {
        if (first == last) return;

        using utility::iter_move;
        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);
        using value_type = typename std::iterator_traits<BidirectionalIterator>::value_type;

        std::deque<value_type> chain;
        for (auto it = first; it != last; ++it) {
            auto value = iter_move(it);
            if (chain.empty()) {
                chain.emplace_back(std::move(value));
                continue;
            }

            if (comp(proj(value), proj(chain.front()))) {
                chain.emplace_front(std::move(value));
                continue;
            }
            if (!comp(proj(value), proj(chain.back()))) {
                chain.emplace_back(std::move(value));
                continue;
            }

            auto pos = std::upper_bound(chain.begin(), chain.end(), proj(value),
                                        [&](const auto& lhs, const auto& rhs) {
                                            return comp(lhs, proj(rhs));
                                        });
            chain.insert(pos, std::move(value));
        }

        for (auto it = first; it != last; ++it) {
            *it = std::move(chain.front());
            chain.pop_front();
        }
    }

    template<typename BidirectionalIterator, typename Compare, typename Projection>
    auto bidirectional_conditional_insertion_sort(BidirectionalIterator first,
                                                  BidirectionalIterator last,
                                                  Compare compare,
                                                  Projection projection)
        -> void
    {
        adaptive_insertion_sort_2way_expansion(std::move(first), std::move(last),
                                               std::move(compare), std::move(projection));
    }

    template<typename BidirectionalIterator, typename Compare, typename Projection>
    auto enhanced_bidirectional_insertion_sort(BidirectionalIterator first,
                                               BidirectionalIterator last,
                                               Compare compare,
                                               Projection projection)
        -> void
    {
        adaptive_insertion_sort_2way_expansion(first, last, compare, projection);
        fast_insertion_sort(std::move(first), std::move(last),
                            std::move(compare), std::move(projection));
    }

    template<typename BidirectionalIterator, typename Compare, typename Projection>
    auto library_sort(BidirectionalIterator first, BidirectionalIterator last,
                      Compare compare, Projection projection)
        -> void
    {
        binary_insertion_sort(std::move(first), std::move(last),
                              std::move(compare), std::move(projection));
    }

    template<typename BidirectionalIterator, typename Compare, typename Projection>
    auto brownian_motus_insertion_sort(BidirectionalIterator first,
                                       BidirectionalIterator last,
                                       Compare compare,
                                       Projection projection)
        -> void
    {
        enhanced_insertion_sort_threshold_swapping(std::move(first), std::move(last),
                                                   std::move(compare), std::move(projection),
                                                   4u);
    }

    template<typename BidirectionalIterator, typename Compare, typename Projection>
    auto clustered_binary_insertion_sort(BidirectionalIterator first,
                                         BidirectionalIterator last,
                                         Compare compare,
                                         Projection projection)
        -> void
    {
        fast_insertion_sort(std::move(first), std::move(last),
                            std::move(compare), std::move(projection));
    }

    template<typename RandomAccessIterator, typename Compare, typename Projection>
    auto shell_sort(RandomAccessIterator first, RandomAccessIterator last,
                    Compare compare, Projection projection)
        -> void
    {
        auto size = std::distance(first, last);
        if (size < 2) return;

        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);
        using difference_type = typename std::iterator_traits<RandomAccessIterator>::difference_type;

        constexpr int gaps[] = { 701, 301, 132, 57, 23, 10, 4, 1 };
        for (int raw_gap: gaps) {
            difference_type gap = static_cast<difference_type>(raw_gap);
            if (gap >= size) continue;

            for (auto it = first + gap; it < last; ++it) {
                auto value = utility::iter_move(it);
                auto j = it;
                while (j - first >= gap && comp(proj(value), proj(*(j - gap)))) {
                    *j = utility::iter_move(j - gap);
                    j -= gap;
                }
                *j = std::move(value);
            }
        }
    }

    template<typename RandomAccessIterator, typename Compare, typename Projection>
    auto histogram_sort(RandomAccessIterator first, RandomAccessIterator last,
                        Compare compare, Projection projection)
        -> void
    {
        auto size = std::distance(first, last);
        if (size < 2) return;

        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);
        using value_type = typename std::iterator_traits<RandomAccessIterator>::value_type;
        using projected_type = std::decay_t<decltype(proj(*first))>;

        if constexpr (!std::is_arithmetic_v<projected_type>) {
            std::stable_sort(first, last,
                             [&](const auto& lhs, const auto& rhs) {
                                 return comp(proj(lhs), proj(rhs));
                             });
            return;
        } else {
            projected_type min_value = proj(*first);
            projected_type max_value = proj(*first);
            for (auto it = std::next(first); it != last; ++it) {
                auto current = proj(*it);
                if (current < min_value) min_value = current;
                if (max_value < current) max_value = current;
            }
            if (min_value == max_value) return;

            auto bucket_count = std::max<std::size_t>(8u, static_cast<std::size_t>(std::sqrt(double(size))));
            std::vector<std::vector<value_type>> buckets(bucket_count);

            const double range = double(max_value) - double(min_value) + 1.0;
            for (auto it = first; it != last; ++it) {
                auto value = proj(*it);
                std::size_t index = static_cast<std::size_t>(
                    (double(value) - double(min_value)) * bucket_count / range
                );
                if (index >= bucket_count) index = bucket_count - 1u;
                buckets[index].push_back(utility::iter_move(it));
            }

            for (auto& bucket: buckets) {
                std::stable_sort(bucket.begin(), bucket.end(),
                                 [&](const auto& lhs, const auto& rhs) {
                                     return comp(proj(lhs), proj(rhs));
                                 });
            }

            auto out = first;
            bool reverse_order = comp(max_value, min_value);
            if (reverse_order) {
                for (auto bucket_it = buckets.rbegin(); bucket_it != buckets.rend(); ++bucket_it) {
                    for (auto& value: *bucket_it) {
                        *out++ = std::move(value);
                    }
                }
            } else {
                for (auto& bucket: buckets) {
                    for (auto& value: bucket) {
                        *out++ = std::move(value);
                    }
                }
            }
        }
    }

    template<typename RandomAccessIterator, typename Compare, typename Projection>
    auto learned_sort(RandomAccessIterator first, RandomAccessIterator last,
                      Compare compare, Projection projection)
        -> void
    {
        auto size = std::distance(first, last);
        if (size < 2) return;

        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);
        using value_type = typename std::iterator_traits<RandomAccessIterator>::value_type;

        std::vector<value_type> values;
        values.reserve(static_cast<std::size_t>(size));
        for (auto it = first; it != last; ++it) {
            values.push_back(utility::iter_move(it));
        }

        auto sample_count = std::max<std::size_t>(8u, static_cast<std::size_t>(std::sqrt(double(size))));
        sample_count = std::min(sample_count, values.size());

        std::vector<value_type> samples;
        samples.reserve(sample_count);
        auto stride = std::max<std::size_t>(1u, values.size() / sample_count);
        for (std::size_t idx = 0; idx < values.size() && samples.size() < sample_count; idx += stride) {
            samples.push_back(values[idx]);
        }
        std::stable_sort(samples.begin(), samples.end(),
                         [&](const auto& lhs, const auto& rhs) {
                             return comp(proj(lhs), proj(rhs));
                         });

        auto bucket_count = std::max<std::size_t>(1u, samples.size());
        std::vector<std::vector<value_type>> buckets(bucket_count);

        for (auto& value: values) {
            auto bucket_it = std::upper_bound(samples.begin(), samples.end(), proj(value),
                                              [&](const auto& lhs, const auto& rhs) {
                                                  return comp(lhs, proj(rhs));
                                              });
            std::size_t index = static_cast<std::size_t>(std::distance(samples.begin(), bucket_it));
            if (index >= bucket_count) index = bucket_count - 1u;
            buckets[index].push_back(std::move(value));
        }

        for (auto& bucket: buckets) {
            std::stable_sort(bucket.begin(), bucket.end(),
                             [&](const auto& lhs, const auto& rhs) {
                                 return comp(proj(lhs), proj(rhs));
                             });
        }

        auto out = first;
        for (auto& bucket: buckets) {
            for (auto& value: bucket) {
                *out++ = std::move(value);
            }
        }
    }

    template<typename RandomAccessIterator, typename Compare, typename Projection>
    auto ck_sort(RandomAccessIterator first, RandomAccessIterator last,
                 Compare compare, Projection projection)
        -> void
    {
        shell_sort(first, last, compare, projection);
        fast_insertion_sort(std::move(first), std::move(last),
                            std::move(compare), std::move(projection));
    }
}

#endif // CPPSORT_DETAIL_EXPERIMENTAL_SORTS_H_
