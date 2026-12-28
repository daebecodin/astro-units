#pragma once

#include "constant_values.h"
#include "math/numeric/numerical.h"
#include "math/throw_if.h"
#include "units/dimension/unit.h"
#include "units/time/astro_time.h"

#include <string_view>

namespace units
{
namespace values = astro::detail::constant_values;

/** Unit descriptors use static symbols. Mass scales store GM in m³/s². */
struct length
{
    using dimension_type = dimensions::length;
    long double meters;
    std::string_view symbol;
    [[nodiscard]] constexpr long double si_scale() const
    {
        return meters;
    }
    constexpr bool operator==(const length &) const = default;
};

struct mass
{
    using dimension_type = dimensions::mass;
    long double gm;
    std::string_view symbol;
    /** Mass in kilograms, \f$M = \mu/G\f$. */
    [[nodiscard]] constexpr long double si_scale() const
    {
        return gm / values::G;
    }
    constexpr bool operator==(const mass &) const = default;
};

struct time
{
    using dimension_type = dimensions::time;
    long double seconds;
    std::string_view symbol;
    [[nodiscard]] constexpr long double si_scale() const
    {
        return seconds;
    }
    constexpr bool operator==(const time &) const = default;
};

/** Preserve nominal mass ratios directly, \f$M_A/M_B = \mu_A/\mu_B\f$. */
[[nodiscard]] constexpr long double conversion_factor(mass from, mass to)
{
    astro::throw_if(!physical_unit(from) || !physical_unit(to),
                    "Conversion requires named, positive finite mass scales");
    return detail::checked_factor(from.gm / to.gm);
}

template <typename U>
concept named_mass = detail::named_unit<U> && std::same_as<std::remove_cvref_t<decltype(U::descriptor)>, mass>;

inline constexpr length meter{1, "m"};
inline constexpr length kilometer{1000, "km"};
inline constexpr length au{values::au, "AU"};
inline constexpr length parsec{values::parsec, "pc"};
inline constexpr length kiloparsec{1e3L * values::parsec, "kpc"};
inline constexpr length megaparsec{1e6L * values::parsec, "Mpc"};

inline constexpr mass kilogram{values::G, "kg"};
inline constexpr mass earth_mass{values::earth_gm, "Mearth"};
inline constexpr mass jupiter_mass{values::jupiter_gm, "Mjup"};
inline constexpr mass solar_mass{values::solar_gm, "Msun"};

inline constexpr time second{1, "s"};
inline constexpr time minute{std::chrono::minutes::period::num, "min"};
inline constexpr time hour{std::chrono::hours::period::num, "h"};
inline constexpr time day{std::chrono::days::period::num, "day"};
inline constexpr time year{astro::julian_years::period::num, "yr"};
inline constexpr time megayear{year.seconds * 1e6L, "Myr"};
inline constexpr time gigayear{year.seconds * 1e9L, "Gyr"};
inline constexpr length light_year{values::c * year.seconds, "ly"};

using meter_t = unit<meter>;
using kilometer_t = unit<kilometer>;
using au_t = unit<au>;
using parsec_t = unit<parsec>;
using kiloparsec_t = unit<kiloparsec>;
using megaparsec_t = unit<megaparsec>;
using light_year_t = unit<light_year>;
using kilogram_t = unit<kilogram>;
using earth_mass_t = unit<earth_mass>;
using jupiter_mass_t = unit<jupiter_mass>;
using solar_mass_t = unit<solar_mass>;
using second_t = unit<second>;
using minute_t = unit<minute>;
using hour_t = unit<hour>;
using day_t = unit<day>;
using year_t = unit<year>;
using megayear_t = unit<megayear>;
using gigayear_t = unit<gigayear>;

using hertz = inverse<second_t>;
using linear_momentum_si = product_unit<kilogram_t, quotient_unit<meter_t, second_t>>;
using specific_angular_momentum_si = quotient_unit<squared<meter_t>, second_t>;
using angular_momentum_si = product_unit<kilogram_t, specific_angular_momentum_si>;

// Orbital velocity and acceleration

struct meter_per_second : quotient_unit<meter_t, second_t>
{
    static constexpr std::string_view symbol = "m/s";
};

struct kilometer_per_second : quotient_unit<kilometer_t, second_t>
{
    static constexpr std::string_view symbol = "km/s";
};

struct au_per_year : quotient_unit<unit<au>, unit<year>>
{
    static constexpr std::string_view symbol = "AU/yr";
};

struct meter_per_second_squared : quotient_unit<meter_t, squared<second_t>>
{
    static constexpr std::string_view symbol = "m/s²";
};

struct kilometer_per_second_squared : quotient_unit<kilometer_t, squared<second_t>>
{
    static constexpr std::string_view symbol = "km/s²";
};

// Gravitational parameter

struct meter_cubed_per_second_squared : quotient_unit<cubed<meter_t>, squared<second_t>>
{
    static constexpr std::string_view symbol = "m³/s²";
};

struct kilometer_cubed_per_second_squared : quotient_unit<cubed<kilometer_t>, squared<second_t>>
{
    static constexpr std::string_view symbol = "km³/s²";
};

struct au_cubed_per_year_squared : quotient_unit<cubed<unit<au>>, squared<unit<year>>>
{
    static constexpr std::string_view symbol = "AU³/yr²";
};

struct gravitational_constant_si : quotient_unit<meter_cubed_per_second_squared, kilogram_t>
{
    static constexpr std::string_view symbol = "m³/(kg·s²)";
};

// Energy and SPH fluid quantities

struct joule_per_kilogram : squared<meter_per_second>
{
    static constexpr std::string_view symbol = "J/kg";
};

struct joule : product_unit<kilogram_t, joule_per_kilogram>
{
    static constexpr std::string_view symbol = "J";
};

struct kilogram_per_cubic_meter : quotient_unit<kilogram_t, cubed<meter_t>>
{
    static constexpr std::string_view symbol = "kg/m³";
};

struct pascal : quotient_unit<joule, cubed<meter_t>>
{
    static constexpr std::string_view symbol = "Pa";
};
} // namespace units
