#ifndef CPPSORT_DETAIL_RUNNING_AVERAGE_INSERTION_SORT_H_
#define CPPSORT_DETAIL_RUNNING_AVERAGE_INSERTION_SORT_H_

#include <iterator>
#include <utility>
#include <cpp-sort/utility/as_function.h>
#include <cpp-sort/utility/iter_move.h>


namespace cppsort::detail
{
    template<typename BidirectionalIterator, typename Compare, typename Projection>
    auto running_average_insertion_sort(BidirectionalIterator first,
                                        BidirectionalIterator last,
                                        Compare compare,
                                        Projection projection)
        -> void
    {
        if (first == last) return;

        using utility::iter_move;
        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        double running_average = static_cast<double>(proj(*first));
        std::size_t count = 1;

        for (BidirectionalIterator cur = std::next(first); cur != last; ++cur) {
            BidirectionalIterator sift = cur;
            BidirectionalIterator sift_1 = std::prev(cur);

            //  EARLY PASS (identical to standard insertion sort)
            if (!comp(proj(*sift), proj(*sift_1))) {
                running_average =
                    (running_average * count + proj(*sift)) / (count + 1);
                ++count;
                continue;
            }

            auto tmp = iter_move(sift);
            auto&& tmp_proj = proj(tmp);

            // 🔹 Direction decision
            if (tmp_proj >= running_average) {
                // Backward insertion (EXACT same loop shape)
                do {
                    *sift = iter_move(sift_1);
                } while (--sift != first && comp(tmp_proj, proj(*--sift_1)));

                *sift = std::move(tmp);
            } else {
                // Forward insertion (mirror logic)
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

            running_average =
                (running_average * count + tmp_proj) / (count + 1);
            ++count;
        }
    }
}

#endif