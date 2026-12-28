#pragma once

#include "quantity_factories.h"
#include "units/angle/angular_rate.h"

#include <ranges>
#include <utility>
#include <vector>

namespace astro
{
/** Explicitly materialize a lazy range. Lvalue inputs are borrowed by transformations. */
template <std::ranges::input_range Range> [[nodiscard]] auto collect(Range &&range)
{
    return std::forward<Range>(range) | std::ranges::to<std::vector>();
}

namespace detail
{
template <typename T> constexpr auto range_magnitude(const T &x)
{
    if constexpr (physical_vector<T>)
    {
        return astro::value(x);
    }
    else
    {
        return x.value();
    }
}

template <typename T> constexpr auto si_magnitude(const T &x)
{
    if constexpr (physical_vector<T>)
    {
        return astro::si(x);
    }
    else if constexpr (requires { x.radians(); })
    {
        return x.radians();
    }
    else
    {
        return x.si();
    }
}

/** A quantity has a magnitude and an SI value. An angle has radians in place of the SI value. */
template <typename T>
concept measurement = physical_vector<std::remove_cvref_t<T>> || requires(T x) {
    x.value();
    x.si();
} || requires(T x) {
    x.value();
    x.radians();
};

template <typename R>
concept measurement_range = convertible_range<R> && measurement<std::ranges::range_reference_t<R>>;
} // namespace detail

template <detail::measurement_range R> [[nodiscard]] constexpr auto value(R &&range)
{
    return detail::transform_range(std::forward<R>(range), [](const auto &x) { return detail::range_magnitude(x); });
}

template <detail::measurement_range R> [[nodiscard]] constexpr auto si(R &&range)
{
    return detail::transform_range(std::forward<R>(range), [](const auto &x) { return detail::si_magnitude(x); });
}
} // namespace astro
