/** @file
 * Print quantities, angles, angular rates and quantity vectors with their units through std::format.
 *
 * Every specification accepted by the stored floating-point type works here and applies to the
 * number alone. The unit follows after one space:
 *
 *     std::format("{}", kilometers(5));            // 5 km
 *     std::format("{:.3f}", au(1.52366));          // 1.524 AU
 *     std::format("{:.1f}", au(1, 0, 0));          // (1.0, 0.0, 0.0) AU
 *     std::format("{}", kilograms(3) * meters(2)); // 6 kg m
 *
 * Include this header, or io.h, only where values are printed. astro.h leaves it out so that
 * calculations do not pay for <format>.
 */
#pragma once

#include "quantity_vector.h"
#include "units/angle/angular_rate.h"

#include <format>
#include <ratio>
#include <string_view>

namespace astro::detail
{
/**
 * Read the magnitude exactly as stored. quantity::value() normalizes ratios and throws when the
 * result is not finite, but a printed diagnostic must be able to show an infinity or NaN.
 */
struct stored_magnitude
{
    template <units::unit_type Unit, math::floating_point Real>
    [[nodiscard]] static constexpr Real of(const quantity<Unit, Real> &q)
    {
        return q.value_;
    }
};

/** Compound units such as product_unit have no symbol until a named unit derives from them. */
template <typename Unit>
concept named_symbol = units::unit_type<Unit> && !std::string_view(Unit::symbol).empty();

/** A dimensional quantity whose unit has a symbol prints the stored number unchanged. */
template <typename Unit>
concept prints_stored_unit = named_symbol<Unit> && !dimensions::is_dimensionless<Unit>;

/**
 * The number that belongs in front of the printed unit.
 * - A named unit keeps its stored value, so printing never rounds through a conversion.
 * - An unnamed unit has no symbol to print, so its value is converted to SI base units.
 * - A ratio is normalized, so kilometers(1) / meters(1) prints 1000.
 * Conversions follow quantity::si(), which throws if the SI value does not fit in Real.
 */
template <units::unit_type Unit, math::floating_point Real>
[[nodiscard]] constexpr Real printed_magnitude(const quantity<Unit, Real> &q)
{
    const auto stored = stored_magnitude::of(q);
    if constexpr (prints_stored_unit<Unit>)
    {
        return stored;
    }
    else
    {
        /* A positive scale cannot change an infinity or NaN. */
        return numeric::finite(stored) ? q.si() : stored;
    }
}

/** Write one base unit raised to a rational power, as in " m", " s^-2" or " m^(3/2)". */
template <typename Exponent, typename Out> Out write_base_unit(Out out, std::string_view symbol)
{
    if constexpr (Exponent::num == 0)
    {
        return out;
    }
    else if constexpr (Exponent::den != 1)
    {
        return std::format_to(out, " {}^({}/{})", symbol, Exponent::num, Exponent::den);
    }
    else if constexpr (Exponent::num != 1)
    {
        return std::format_to(out, " {}^{}", symbol, Exponent::num);
    }
    else
    {
        return std::format_to(out, " {}", symbol);
    }
}

/** Write a space and the unit. A ratio has no unit, so nothing is written. */
template <units::unit_type Unit, typename Out> Out write_unit(Out out)
{
    if constexpr (prints_stored_unit<Unit>)
    {
        return std::format_to(out, " {}", Unit::symbol);
    }
    else
    {
        using dimension = dimensions::dimension_of_t<Unit>;
        out = write_base_unit<typename dimension::mass>(out, units::kilogram.symbol);
        out = write_base_unit<typename dimension::length>(out, units::meter.symbol);
        return write_base_unit<typename dimension::time>(out, units::second.symbol);
    }
}

/** Plain text symbols, which match the "rad" labels on the orbital element plots. */
template <angle_unit Unit>
inline constexpr std::string_view angle_symbol = [] {
    using enum angle_unit;
    switch (Unit)
    {
    case radian:
        return "rad";
    case degree:
        return "deg";
    case arcminute:
        return "arcmin";
    case arcsecond:
        return "arcsec";
    }
}();
} // namespace astro::detail

/** Print a quantity as "number unit". Width, precision and notation apply to the number. */
template <astro::units::unit_type Unit, astro::math::floating_point Real>
struct std::formatter<astro::quantity<Unit, Real>, char> : std::formatter<Real, char>
{
    auto format(const astro::quantity<Unit, Real> &q, auto &context) const
    {
        const auto out = std::formatter<Real, char>::format(astro::detail::printed_magnitude(q), context);
        return astro::detail::write_unit<Unit>(out);
    }
};

/** Print an angle in its stored unit without removing complete turns, as in "720 deg". */
template <astro::angle_unit Unit, astro::math::floating_point Real>
struct std::formatter<astro::angle<Unit, Real>, char> : std::formatter<Real, char>
{
    auto format(const astro::angle<Unit, Real> &angle, auto &context) const
    {
        const auto out = std::formatter<Real, char>::format(angle.value(), context);
        return std::format_to(out, " {}", astro::detail::angle_symbol<Unit>);
    }
};

/** Print an angular rate in its stored units, as in "0.9856 deg/day". The time unit needs a symbol. */
template <astro::angle_unit Angle, astro::detail::named_symbol Time, astro::math::floating_point Real>
struct std::formatter<astro::angular_rate<Angle, Time, Real>, char> : std::formatter<Real, char>
{
    auto format(const astro::angular_rate<Angle, Time, Real> &rate, auto &context) const
    {
        const auto out = std::formatter<Real, char>::format(rate.value(), context);
        return std::format_to(out, " {}/{}", astro::detail::angle_symbol<Angle>, Time::symbol);
    }
};

/**
 * Print a vec2 or vec3 of quantities with one shared unit, as in "(1, 0, 0) AU".
 * The specification applies to each component, so a width lines up columns of vectors.
 */
template <astro::physical_vector Vector>
struct std::formatter<Vector, char>
    : std::formatter<typename astro::detail::component_t<Vector>::value_type, char>
{
    using component = astro::detail::component_t<Vector>;
    using number = std::formatter<typename component::value_type, char>;

    auto format(const Vector &v, auto &context) const
    {
        /* Each number starts where the text before it ended. */
        const auto write = [&](std::string_view before, const component &q) {
            context.advance_to(std::format_to(context.out(), "{}", before));
            context.advance_to(number::format(astro::detail::printed_magnitude(q), context));
        };
        write("(", v.x);
        write(", ", v.y);
        if constexpr (astro::detail::spatial<Vector>)
        {
            write(", ", v.z);
        }
        return astro::detail::write_unit<typename component::unit_type>(std::format_to(context.out(), ")"));
    }
};
