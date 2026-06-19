#ifndef CPPSORT_DETAIL_IMPROVED_GAIS_INSERTION_SORT_H_
#define CPPSORT_DETAIL_IMPROVED_GAIS_INSERTION_SORT_H_

////////////////////////////////////////////////////////////
// Headers
////////////////////////////////////////////////////////////
#include <iterator>
#include <utility>
#include <vector>
#include <type_traits>
#include <cpp-sort/utility/as_function.h>
#include <cpp-sort/utility/iter_move.h>
#include "improvedGAIS.h"

namespace cppsort::detail
{
    // Wrapper to adapt improvedGAIS (which works on std::vector<double>)
    // to the cpp-sort framework (which uses iterators and comparators)
    template<typename BidirectionalIterator, typename Compare, typename Projection>
    auto improved_gais_insertion_sort(BidirectionalIterator first,
                                      BidirectionalIterator last,
                                      Compare compare,
                                      Projection projection)
        -> void
    {
        if (first == last) return;

        using utility::iter_move;
        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        // Copy projected elements to a vector
        using projected_t = std::decay_t<decltype(proj(*first))>;
        using value_type = std::decay_t<decltype(*first)>;
        
        std::vector<value_type> original_values;
        std::vector<projected_t> v;
        
        for (auto it = first; it != last; ++it) {
            original_values.push_back(*it);
            v.push_back(proj(*it));
        }

        // For now, only support std::less<> and double (matching improvedGAIS.h)
        // If using default comparator and double type, call the optimized gais_sort directly
        if (std::is_same_v<projected_t, double>) {
            // Call the original optimized gais_sort
            gais_sort(v);
            
            // Copy sorted values back
            auto it = first;
            for (const auto& val : v) {
                *it++ = val;
            }
        } else {
            // Fallback to standard binary insertion sort for non-double types
            for (auto cur = std::next(first); cur != last; ++cur) {
                auto key = *cur;
                auto key_proj = proj(key);
                
                // Early exit: already in place
                auto prev = std::prev(cur);
                if (!comp(key_proj, proj(*prev))) {
                    continue;
                }
                
                // Binary search for insertion position
                auto pos = first;
                auto hi = prev;
                int lo_dist = 0;
                int hi_dist = std::distance(first, hi);
                
                while (lo_dist < hi_dist) {
                    int mid_dist = lo_dist + (hi_dist - lo_dist) / 2;
                    auto mid = first;
                    std::advance(mid, mid_dist);
                    if (comp(key_proj, proj(*mid))) {
                        hi_dist = mid_dist;
                    } else {
                        lo_dist = mid_dist + 1;
                    }
                }
                
                auto insert_pos = first;
                std::advance(insert_pos, lo_dist);
                
                // Shift and insert
                for (auto it = cur; it != insert_pos; it = std::prev(it)) {
                    *it = *std::prev(it);
                }
                *insert_pos = key;
            }
        }
    }
}

#endif // CPPSORT_DETAIL_IMPROVED_GAIS_INSERTION_SORT_H_
