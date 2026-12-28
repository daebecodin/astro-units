#pragma once

#include "angle.h"

#include <cmath>

namespace astro
{
/** Trigonometric functions take a tagged angle and evaluate in radians. */
template <angle_unit U, math::floating_point R> [[nodiscard]] constexpr R sin(angle<U, R> x)
{
    return std::sin(x.radians());
}

template <angle_unit U, math::floating_point R> [[nodiscard]] constexpr R cos(angle<U, R> x)
{
    return std::cos(x.radians());
}

template <angle_unit U, math::floating_point R> [[nodiscard]] constexpr R tan(angle<U, R> x)
{
    return std::tan(x.radians());
}

/** Inverse trigonometric functions return the principal angle in radians. */
template <math::arithmetic T> [[nodiscard]] constexpr auto asin(T x)
{
    return radians(std::asin(x));
}

template <math::arithmetic T> [[nodiscard]] constexpr auto acos(T x)
{
    return radians(std::acos(x));
}

template <math::arithmetic T> [[nodiscard]] constexpr auto atan(T x)
{
    return radians(std::atan(x));
}

/** Signed direction of \f$(x,y)\f$ from the positive x-axis. */
template <math::arithmetic Y, math::arithmetic X> [[nodiscard]] constexpr auto atan2(Y y, X x)
{
    return radians(std::atan2(y, x));
}

/** Convert compatible coordinates to a common unit before computing the direction. */
template <units::unit_type A, math::floating_point Y, units::unit_type B, math::floating_point X>
    requires dimensions::same_dimension<A, B>
[[nodiscard]] constexpr auto atan2(quantity<A, Y> y, quantity<B, X> x)
{
    using common = quantity<A, long double>;
    const auto theta = std::atan2(common{y}.value(), common{x}.value());
    return radians(numeric::checked_cast<std::common_type_t<X, Y>>(theta));
}

/** Reduce an angle to \f$[0,T)\f$ in its original unit, where T is one turn. */
template <angle_unit U, math::floating_point R> [[nodiscard]] constexpr auto wrap_positive(angle<U, R> theta)
{
    constexpr auto turn = detail::full_turn<U, R>;
    return angle<U, R>{numeric::wrap_positive_turn(theta.value(), turn)};
}

/** Reduce an angle to \f$[-T/2,T/2)\f$ without losing small negative angles. */
template <angle_unit U, math::floating_point R> [[nodiscard]] constexpr auto wrap_signed(angle<U, R> theta)
{
    constexpr auto turn = detail::full_turn<U, R>;
    const auto x = std::remainder(theta.value(), turn);
    return angle<U, R>{numeric::equal_to(x, turn / 2) ? -x : x};
}
} // namespace astro
