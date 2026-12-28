#pragma once

#include "quantity_vector.h"
#include "math/throw_if.h"

namespace astro
{
template <typename T>
concept mass_quantity = quantity_of<T, dimensions::mass>;
template <typename T>
concept gm_quantity = quantity_of<T, dimensions::gravitational_parameter>;
template <typename T>
concept gravity_source = mass_quantity<T> || gm_quantity<T>;
template <typename T>
concept length_quantity = quantity_of<T, dimensions::length>;
template <typename T>
concept time_quantity = quantity_of<T, dimensions::time>;
template <typename T>
concept velocity_quantity = quantity_of<T, dimensions::velocity>;
template <typename T>
concept energy_quantity = quantity_of<T, dimensions::energy>;
template <typename T>
concept specific_energy_quantity = quantity_of<T, dimensions::specific_energy>;
template <typename T>
concept frequency_quantity = quantity_of<T, dimensions::frequency>;
template <typename T>
concept scalar_ratio = math::arithmetic<T> || quantity_of<T, dimensions::dimensionless>;

template <typename V>
concept position_vector = physical_vector<V> && length_quantity<detail::component_t<V>>;

template <typename V>
concept velocity_vector = physical_vector<V> && velocity_quantity<detail::component_t<V>>;

template <typename P, typename V>
concept orbital_pair = position_vector<P> && velocity_vector<V> && detail::same_size_vectors<P, V>;

template <typename U, typename D>
concept unit_for = units::unit_type<U> && dimensions::same_dimension<U, D>;

namespace detail
{
template <typename U, typename D>
concept optional_unit = std::same_as<U, void> || unit_for<U, D>;

template <typename U, typename Default> using output_unit = std::conditional_t<std::same_as<U, void>, Default, U>;

/** Widen before conversion so an intermediate float does not limit the SI range. */
template <physical_quantity Q> constexpr long double si_value(const Q &q)
{
    using unit = typename Q::unit_type;
    return quantity<unit, long double>{q}.si();
}

[[nodiscard]] constexpr auto si_vector(const physical_vector auto &v)
{
    return map_vector([](auto x) { return si_value(x); }, v);
}

constexpr long double ratio_value(scalar_ratio auto x)
{
    if constexpr (physical_quantity<decltype(x)>)
    {
        return si_value(x);
    }
    else
    {
        return x;
    }
}

constexpr long double positive_or_throw(long double value)
{
    throw_if<std::domain_error>(!numeric::positive_finite(value), "Expected a positive finite physical magnitude");
    return value;
}
} // namespace detail
} // namespace astro
