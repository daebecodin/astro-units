/** @file
 * One callable object per unit, such as days or kilometers.
 * It needs only the standard library, so quantities and angles can share it.
 */
#pragma once

#include <concepts>
#include <ranges>
#include <type_traits>
#include <utility>

namespace astro::detail
{
/** A list whose elements can be converted lazily: a container, an array or a view. */
template <typename R>
concept convertible_range =
    std::ranges::input_range<R> && (std::ranges::viewable_range<R> || std::is_lvalue_reference_v<R>);

/** Borrow named move-only views, own temporary containers and compose temporary views. */
template <convertible_range R, typename F> constexpr auto transform_range(R &&range, F convert)
{
    if constexpr (std::ranges::viewable_range<R>)
    {
        return std::views::transform(std::forward<R>(range), convert);
    }
    else
    {
        return std::views::transform(std::ranges::ref_view{range}, convert);
    }
}

/**
 * Give a converter for single values the same call for lists.
 *
 *     inline constexpr detail::unit_factory<detail::to_unit<units::day_t>> days{};
 *
 *     days(5)             // one quantity
 *     days(hours(48))     // converts a quantity of the same dimension
 *     days(samples)       // converts each element of a list
 *
 * `Convert` decides which single values are accepted. A list is accepted when `Convert` accepts its
 * elements.
 *
 * - The list result is lazy. Each element is converted when it is read, and a named list is borrowed,
 *   so it must outlive the result. A temporary list is moved into the result.
 *   Use collect() to store the converted values.
 * - The unit is an object, not a function, so it can be passed on:
 *   `std::views::transform(samples, days)`.
 * - It takes no explicit template argument. Write `days(5.0f)` to choose the number type.
 */
template <class Convert> struct unit_factory : Convert
{
    using Convert::operator();

    template <convertible_range R>
        requires std::invocable<const Convert &, std::ranges::range_reference_t<R>>
    [[nodiscard]] constexpr auto operator()(R &&range) const
    {
        return transform_range(std::forward<R>(range), Convert{});
    }
};
} // namespace astro::detail
