#ifndef CPPSORT_SORTERS_HISTOGRAM_SORTER_H_
#define CPPSORT_SORTERS_HISTOGRAM_SORTER_H_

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
        struct histogram_sorter_impl
        {
            template<
                typename RandomAccessIterator,
                typename Compare = std::less<>,
                typename Projection = utility::identity,
                typename = detail::enable_if_t<
                    is_projection_iterator_v<Projection, RandomAccessIterator, Compare>
                >
            >
            auto operator()(RandomAccessIterator first, RandomAccessIterator last,
                            Compare compare={}, Projection projection={}) const
                -> void
            {
                static_assert(
                    std::is_base_of_v<
                        iterator_category,
                        iterator_category_t<RandomAccessIterator>
                    >,
                    "histogram_sorter requires at least random-access iterators"
                );

                histogram_sort(std::move(first), std::move(last),
                               std::move(compare), std::move(projection));
            }

            using iterator_category = std::random_access_iterator_tag;
            using is_always_stable = std::true_type;
        };
    }

    struct histogram_sorter:
        sorter_facade<detail::histogram_sorter_impl>
    {};

    inline constexpr histogram_sorter histogram_sort_algorithm{};
}

#endif // CPPSORT_SORTERS_HISTOGRAM_SORTER_H_
