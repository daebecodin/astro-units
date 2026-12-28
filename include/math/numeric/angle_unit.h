#pragma once

#include "math/concepts.h"

#include <numbers>

namespace astro
{
enum class angle_unit
{
    radian,
    degree,
    arcminute,
    arcsecond
};

namespace detail
{
/** One complete turn is \f$2\pi\f$ radians or 360 degrees. */
template <angle_unit Unit, math::floating_point Real>
inline constexpr Real full_turn = [] {
    if constexpr (Unit == angle_unit::radian)
    {
        return Real{2} * std::numbers::pi_v<Real>;
    }
    if constexpr (Unit == angle_unit::degree)
    {
        return Real{360};
    }
    if constexpr (Unit == angle_unit::arcminute)
    {
        return Real{21600};
    }
    return Real{1296000};
}();

template <angle_unit From, angle_unit To, math::floating_point R = long double>
inline constexpr R angle_factor = full_turn<To, R> / full_turn<From, R>;
} // namespace detail
} // namespace astro
