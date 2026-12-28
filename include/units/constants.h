#pragma once

#include "constant_values.h"
#include "units/quantity/quantity_factories.h"

namespace astro::constants
{
namespace values = astro::detail::constant_values;

/** Newtonian gravitational constant in m³/(kg·s²) and vacuum light speed in m/s. */
inline constexpr quantity<units::gravitational_constant_si, long double> G{values::G};
inline constexpr auto c = meters_per_second(values::c);

/** SI lengths and elapsed time for one Julian year. */
inline constexpr auto au = meters(values::au);
inline constexpr auto parsec = meters(values::parsec);
inline constexpr auto light_year = meters(units::light_year.meters);
inline constexpr auto julian_year = seconds(units::year.seconds);

/** Nominal gravitational parameters in m³/s², distinct from the preset ephemeris data. */
inline constexpr auto solar_gm = meters_cubed_per_second_squared(values::solar_gm);
inline constexpr auto earth_gm = meters_cubed_per_second_squared(values::earth_gm);
inline constexpr auto jupiter_gm = meters_cubed_per_second_squared(values::jupiter_gm);

/** Nominal mass units keep the original GM scale until a conversion is requested. */
inline constexpr auto solar_mass = solar_masses(1.0L);
inline constexpr auto earth_mass = earth_masses(1.0L);
inline constexpr auto jupiter_mass = jupiter_masses(1.0L);
} // namespace astro::constants
