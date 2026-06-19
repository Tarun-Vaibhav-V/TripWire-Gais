#ifndef CPPSORT_SORTERS_ENHANCED_BIDIRECTIONAL_INSERTION_SORTER_H_
#define CPPSORT_SORTERS_ENHANCED_BIDIRECTIONAL_INSERTION_SORTER_H_

#include <functional>
#include <iterator>
#include <type_traits>
#include <utility>
#include <cpp-sort/sorter_facade.h>
#include <cpp-sort/sorter_traits.h>
#include <cpp-sort/utility/functional.h>
#include "../detail/experimental_sorts.h"
#include "../detail/iterator_traits.h"
#include "../detail/type_traits.h"

namespace cppsort
{
    namespace detail
    {
        struct enhanced_bidirectional_insertion_sorter_impl
        {
            template<
                typename BidirectionalIterator,
                typename Compare = std::less<>,
                typename Projection = utility::identity,
                typename = detail::enable_if_t<
                    is_projection_iterator_v<Projection, BidirectionalIterator, Compare>
                >
            >
            auto operator()(BidirectionalIterator first, BidirectionalIterator last,
                            Compare compare={}, Projection projection={}) const
                -> void
            {
                static_assert(
                    std::is_base_of_v<
                        iterator_category,
                        iterator_category_t<BidirectionalIterator>
                    >,
                    "enhanced_bidirectional_insertion_sorter requires at least bidirectional iterators"
                );

                enhanced_bidirectional_insertion_sort(std::move(first), std::move(last),
                                                      std::move(compare), std::move(projection));
            }

            using iterator_category = std::bidirectional_iterator_tag;
            using is_always_stable = std::true_type;
        };
    }

    struct enhanced_bidirectional_insertion_sorter:
        sorter_facade<detail::enhanced_bidirectional_insertion_sorter_impl>
    {};

    inline constexpr enhanced_bidirectional_insertion_sorter enhanced_bidirectional_insertion_sort{};
}

#endif // CPPSORT_SORTERS_ENHANCED_BIDIRECTIONAL_INSERTION_SORTER_H_
