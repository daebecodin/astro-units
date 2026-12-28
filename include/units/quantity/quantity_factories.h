#pragma once

#include "quantity_vector.h"
#include "unit_factory.h"

#include <type_traits>

namespace astro
{
namespace detail
{
/** Integral input defaults to double so later division retains fractions. */
template <units::unit_type U, math::arithmetic T> [[nodiscard]] constexpr auto make_quantity(T value)
{
    using real = numeric::floating_type<T>;
    return quantity<U, real>{static_cast<real>(value)};
}

/** Numbers acquire the requested unit. Quantities convert to it. */
template <typename T, typename U>
concept scalar_input = math::arithmetic<T> || quantity_of<T, U>;

template <units::unit_type U, quantity_of<U> Q> [[nodiscard]] constexpr auto make_quantity(const Q &q)
{
    return q.template convert<U>();
}

/** Accept a single compatible scalar or vector, or two or three raw coordinates. */
template <typename U, typename T, typename... Rest>
concept coordinate_input =
    (sizeof...(Rest) == 0 && (scalar_input<T, U> || (vector<T> && scalar_input<component_t<T>, U>))) ||
    ((sizeof...(Rest) == 1 || sizeof...(Rest) == 2) && math::arithmetic<T> && (math::arithmetic<Rest> && ...));

template <units::unit_type U, vector V>
    requires scalar_input<component_t<V>, U>
[[nodiscard]] constexpr auto make_quantity(const V &v)
{
    if constexpr (physical_vector<V>)
    {
        return astro::convert<U>(v);
    }
    else
    {
        return map_vector([](auto x) { return make_quantity<U>(x); }, v);
    }
}

template <units::unit_type U, math::arithmetic... T>
    requires(sizeof...(T) == 2 || sizeof...(T) == 3)
[[nodiscard]] constexpr auto make_quantity(T... components)
{
    using common = std::common_type_t<T...>;
    if constexpr (sizeof...(T) == 2)
    {
        return vec2{make_quantity<U>(static_cast<common>(components))...};
    }
    else
    {
        return vec3{make_quantity<U>(static_cast<common>(components))...};
    }
}

/** Give a number the unit U, or convert a quantity of the same dimension to it. */
template <units::unit_type U> struct to_unit
{
    template <scalar_input<U> T> [[nodiscard]] constexpr auto operator()(T value) const
    {
        return make_quantity<U>(value);
    }
};

/** As to_unit, and also for vectors. Two or three numbers become the coordinates of a vector. */
template <units::unit_type U> struct to_vector_unit
{
    template <typename T, typename... Rest>
        requires coordinate_input<U, T, Rest...>
    [[nodiscard]] constexpr auto operator()(T first, Rest... rest) const
    {
        return make_quantity<U>(first, rest...);
    }
};
} // namespace detail

/*
 * One object per unit. Each takes a number, a quantity to convert, or a list of either. Lengths,
 * velocities and accelerations also take vectors: au(1, 0, 0). See unit_factory.h.
 */

// Time in Julian years and subdivisions of a day
inline constexpr detail::unit_factory<detail::to_unit<units::second_t>> seconds{};
inline constexpr detail::unit_factory<detail::to_unit<units::minute_t>> minutes{};
inline constexpr detail::unit_factory<detail::to_unit<units::hour_t>> hours{};
inline constexpr detail::unit_factory<detail::to_unit<units::day_t>> days{};
inline constexpr detail::unit_factory<detail::to_unit<units::year_t>> years{};
inline constexpr detail::unit_factory<detail::to_unit<units::megayear_t>> megayears{};
inline constexpr detail::unit_factory<detail::to_unit<units::gigayear_t>> gigayears{};

// Length and mass
inline constexpr detail::unit_factory<detail::to_vector_unit<units::meter_t>> meters{};
inline constexpr detail::unit_factory<detail::to_vector_unit<units::kilometer_t>> kilometers{};
inline constexpr detail::unit_factory<detail::to_vector_unit<units::au_t>> au{};
inline constexpr detail::unit_factory<detail::to_vector_unit<units::parsec_t>> parsecs{};
inline constexpr detail::unit_factory<detail::to_vector_unit<units::kiloparsec_t>> kiloparsecs{};
inline constexpr detail::unit_factory<detail::to_vector_unit<units::megaparsec_t>> megaparsecs{};
inline constexpr detail::unit_factory<detail::to_vector_unit<units::light_year_t>> light_years{};
inline constexpr detail::unit_factory<detail::to_unit<units::kilogram_t>> kilograms{};
inline constexpr detail::unit_factory<detail::to_unit<units::earth_mass_t>> earth_masses{};
inline constexpr detail::unit_factory<detail::to_unit<units::jupiter_mass_t>> jupiter_masses{};
inline constexpr detail::unit_factory<detail::to_unit<units::solar_mass_t>> solar_masses{};

// Orbital velocity and acceleration
inline constexpr detail::unit_factory<detail::to_vector_unit<units::meter_per_second>> meters_per_second{};
inline constexpr detail::unit_factory<detail::to_vector_unit<units::kilometer_per_second>> kilometers_per_second{};
inline constexpr detail::unit_factory<detail::to_vector_unit<units::au_per_year>> au_per_year{};
inline constexpr detail::unit_factory<detail::to_vector_unit<units::meter_per_second_squared>>
    meters_per_second_squared{};
inline constexpr detail::unit_factory<detail::to_vector_unit<units::kilometer_per_second_squared>>
    kilometers_per_second_squared{};

// Gravitational parameter
inline constexpr detail::unit_factory<detail::to_unit<units::meter_cubed_per_second_squared>>
    meters_cubed_per_second_squared{};
inline constexpr detail::unit_factory<detail::to_unit<units::kilometer_cubed_per_second_squared>>
    kilometers_cubed_per_second_squared{};
inline constexpr detail::unit_factory<detail::to_unit<units::au_cubed_per_year_squared>> au_cubed_per_year_squared{};

// Energy and SPH fluid quantities
inline constexpr detail::unit_factory<detail::to_unit<units::joule_per_kilogram>> joules_per_kilogram{};
inline constexpr detail::unit_factory<detail::to_unit<units::joule>> joules{};
inline constexpr detail::unit_factory<detail::to_unit<units::kilogram_per_cubic_meter>> kilograms_per_cubic_meter{};
inline constexpr detail::unit_factory<detail::to_unit<units::pascal>> pascals{};
} // namespace astro
