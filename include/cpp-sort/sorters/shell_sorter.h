#ifndef CPPSORT_SORTERS_SHELL_SORTER_H_
#define CPPSORT_SORTERS_SHELL_SORTER_H_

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
        struct shell_sorter_impl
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
                    "shell_sorter requires at least random-access iterators"
                );

                shell_sort(std::move(first), std::move(last),
                           std::move(compare), std::move(projection));
            }

            using iterator_category = std::random_access_iterator_tag;
        };
    }

    struct shell_sorter:
        sorter_facade<detail::shell_sorter_impl>
    {};

    inline constexpr shell_sorter shell_sort{};
}

#endif // CPPSORT_SORTERS_SHELL_SORTER_H_
