#pragma once

#include "unit_system.h"
#include "math/throw_if.h"
#include "units/quantity/mass_conversion.h"

namespace units
{
using astro::gravity_source;
using astro::quantity_of;

namespace detail
{
template <quantity_of<dimensions::length> Length> constexpr long double reference_length(const Length &distance)
{
    return checked_factor(distance.template convert<meter, long double>().value());
}

template <quantity_of<dimensions::time> Time> constexpr long double reference_time(const Time &period)
{
    return checked_factor(period.template convert<second, long double>().value());
}

template <gravity_source Source> constexpr long double reference_gm(const Source &source)
{
    astro::throw_if(!numeric::positive_finite(source.value()), "Reference mass or GM must be finite and positive");
    return checked_factor(gravitational_parameter(source).value());
}

constexpr unit_system reference_system(long double L, long double mu, long double T, unit_system_mode mode)
{
    const unit_system result{{L, "L0"}, {mu, "M0"}, {T, "T0"}, mode};
    (void)result.G<long double>();
    return result;
}

/** Compute a positive scale power with no intermediate cubing overflow. */
template <int N> constexpr binary_scale power_of(long double value)
{
    return binary_power<std::ratio<N>>(value);
}

constexpr long double derived_scale(binary_scale numerator, binary_scale denominator, int degree = 1)
{
    const auto ratio = divide_scales(numerator, denominator);
    return compose_scale<long double>(scale_root(ratio, degree));
}
} // namespace detail

/** Physical references supplied independently. The mass reference may also be a GM. */
template <quantity_of<dimensions::length> Length, gravity_source Source, quantity_of<dimensions::time> Time>
[[nodiscard]] constexpr unit_system custom(const Length &distance, const Source &source, const Time &period)
{
    return detail::reference_system(detail::reference_length(distance), detail::reference_gm(source),
                                    detail::reference_time(period), unit_system_mode::physical);
}

/** Length and mass determine \f$T_0=\sqrt{G_* L_0^3/\mu_0}\f$. */
template <quantity_of<dimensions::length> Length, gravity_source Source>
[[nodiscard]] constexpr unit_system normalized(const Length &distance, const Source &source, long double G = 1)
{
    const auto L = detail::reference_length(distance);
    const auto mu = detail::reference_gm(source);
    const auto numerator = multiply_scales(detail::power_of<1>(G), detail::power_of<3>(L));
    const auto T = detail::derived_scale(numerator, detail::power_of<1>(mu), 2);
    return detail::reference_system(L, mu, T, unit_system_mode::normalized_physical);
}

/** Length and time determine \f$\mu_0=G_* L_0^3/T_0^2\f$. */
template <quantity_of<dimensions::length> Length, quantity_of<dimensions::time> Time>
[[nodiscard]] constexpr unit_system normalized(const Length &distance, const Time &period, long double G = 1)
{
    const auto L = detail::reference_length(distance);
    const auto T = detail::reference_time(period);
    const auto numerator = multiply_scales(detail::power_of<1>(G), detail::power_of<3>(L));
    const auto mu = detail::derived_scale(numerator, detail::power_of<2>(T));
    return detail::reference_system(L, mu, T, unit_system_mode::normalized_physical);
}

/** Mass and time determine \f$L_0=\sqrt[3]{\mu_0 T_0^2/G_*}\f$. */
template <gravity_source Source, quantity_of<dimensions::time> Time>
[[nodiscard]] constexpr unit_system normalized(const Source &source, const Time &period, long double G = 1)
{
    const auto mu = detail::reference_gm(source);
    const auto T = detail::reference_time(period);
    const auto numerator = multiply_scales(detail::power_of<1>(mu), detail::power_of<2>(T));
    const auto L = detail::derived_scale(numerator, detail::power_of<1>(G), 3);
    return detail::reference_system(L, mu, T, unit_system_mode::normalized_physical);
}
} // namespace units
