#ifndef CPPSORT_DETAIL_GLOBAL_AVERAGE_INSERTION_SORT_H_
#define CPPSORT_DETAIL_GLOBAL_AVERAGE_INSERTION_SORT_H_

////////////////////////////////////////////////////////////
// Headers
////////////////////////////////////////////////////////////
#include <iterator>
#include <utility>
#include <type_traits>
#include <algorithm> // for std::max
#include <cpp-sort/utility/as_function.h>
#include <cpp-sort/utility/iter_move.h>

namespace cppsort::detail
{
    template<typename BidirectionalIterator, typename Compare, typename Projection>
    auto global_average_insertion_sort(BidirectionalIterator first,
                                       BidirectionalIterator last,
                                       Compare compare,
                                       Projection projection)
        -> void
    {
        if (first == last) return;

        using utility::iter_move;
        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        using difference_type = typename std::iterator_traits<BidirectionalIterator>::difference_type;

        ////////////////////////////////////////////////////////////
        // Compute size
        ////////////////////////////////////////////////////////////

        difference_type n = std::distance(first, last);
        if (n <= 1) return;

        ////////////////////////////////////////////////////////////
        // Phase 0: threshold-based simple swapping (10% of n)
        ////////////////////////////////////////////////////////////

        difference_type threshold = std::max<difference_type>(1, n / 10);
        difference_type swaps = 0;

        for (auto it = std::next(first); it != last && swaps < threshold; ++it)
        {
            auto curr = it;

            while (curr != first)
            {
                auto prev = std::prev(curr);

                if (!comp(proj(*curr), proj(*prev))) {
                    break;
                }

                std::iter_swap(prev, curr);
                curr = prev;

                ++swaps;
                if (swaps >= threshold) break;
            }
        }

        ////////////////////////////////////////////////////////////
        // Compute global average (INTEGER VERSION)
        ////////////////////////////////////////////////////////////

        using projected_t = std::decay_t<decltype(proj(*first))>;

        projected_t sum = projected_t{};
        std::size_t count = 0;

        for (auto it = first; it != last; ++it) {
            sum += proj(*it);
            ++count;
        }

        projected_t global_average = sum / static_cast<projected_t>(count);

        ////////////////////////////////////////////////////////////
        // Insertion sort loop (GAIS)
        ////////////////////////////////////////////////////////////

        for (BidirectionalIterator cur = std::next(first); cur != last; ++cur) {
            BidirectionalIterator sift   = cur;
            BidirectionalIterator sift_1 = std::prev(cur);

            // Early pass (standard insertion sort check)
            if (!comp(proj(*sift), proj(*sift_1))) {
                continue;
            }

            auto tmp = iter_move(sift);
            auto&& tmp_proj = proj(tmp);

            ////////////////////////////////////////////////////////////
            // Direction decision using integer global average
            ////////////////////////////////////////////////////////////

            if (tmp_proj >= global_average) {
                // Backward insertion
                do {
                    *sift = iter_move(sift_1);
                } while (--sift != first && comp(tmp_proj, proj(*--sift_1)));

                *sift = std::move(tmp);
            } else {
                // Forward insertion
                BidirectionalIterator front = first;

                while (front != cur && comp(proj(*front), tmp_proj)) {
                    ++front;
                }

                do {
                    *sift = iter_move(sift_1);
                    --sift;
                    --sift_1;
                } while (sift != front);

                *sift = std::move(tmp);
            }
        }
    }
}

#endif // CPPSORT_DETAIL_GLOBAL_AVERAGE_INSERTION_SORT_H_