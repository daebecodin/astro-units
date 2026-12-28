#pragma once

#include "quantity.h"
#include "math/throw_if.h"

#include <algorithm>
#include <cmath>
#include <ratio>
#include <stdexcept>
#include <type_traits>

namespace astro
{
namespace detail
{
// A dimensionless value() already includes its unit scale.
template <units::unit_type U>
using magnitude_unit = std::conditional_t<dimensions::is_dimensionless<U>, units::unity, U>;

/** Evaluate a²/b for positive magnitudes without overflowing the intermediate square. */
constexpr long double square_over(long double a, long double b)
{
    const auto numerator = units::detail::binary_power<std::ratio<2>>(a);
    const auto ratio = divide_scales(numerator, units::detail::split_scale(b));
    return units::detail::compose_scale<long double>(ratio);
}

/** Validate the real domain after reducing p/q to lowest terms. */
template <typename Ratio, math::floating_point Real> constexpr void check_power_domain(Real x)
{
    constexpr bool even_root = Ratio::den % 2 == 0;
    constexpr bool negative_power = Ratio::num < 0;
    throw_if<std::domain_error>(!numeric::finite(x), "Quantity power requires a finite magnitude");
    throw_if<std::domain_error>(even_root && numeric::less_than(x, Real{0}), "Even root of a negative quantity");
    throw_if<std::domain_error>(negative_power && numeric::zero(x), "Negative power of a zero quantity");
}

/** Evaluate \f$x^{p/q}\f$ for finite, strictly positive x. */
template <typename Ratio, math::floating_point Real> constexpr Real positive_power(Real x)
{
    if constexpr (std::ratio_equal_v<Ratio, std::ratio<2>>)
    {
        return x * x;
    }
    if constexpr (std::ratio_equal_v<Ratio, std::ratio<3>>)
    {
        return x * x * x;
    }
    if constexpr (std::ratio_equal_v<Ratio, std::ratio<-1>>)
    {
        return Real{1} / x;
    }
    if consteval
    {
        return units::detail::power_scale<Ratio>(x);
    }
    if constexpr (std::ratio_equal_v<Ratio, std::ratio<1, 2>>)
    {
        return std::sqrt(x);
    }
    if constexpr (std::ratio_equal_v<Ratio, std::ratio<1, 3>>)
    {
        return std::cbrt(x);
    }
    return std::pow(x, static_cast<Real>(Ratio::num) / Ratio::den);
}

/** For odd q, \f$(-x)^{p/q}=(-1)^p x^{p/q}\f$. Define zero to power zero as one. */
template <typename Ratio, math::floating_point Real> constexpr Real power_value(Real x)
{
    check_power_domain<Ratio>(x);
    constexpr bool zero_power = Ratio::num == 0;
    if constexpr (zero_power)
    {
        return Real{1};
    }
    if (numeric::zero(x))
    {
        return Real{0};
    }

    const auto magnitude = positive_power<Ratio>(numeric::absolute_value(x));
    throw_if(!numeric::positive_finite(magnitude), "Quantity power is out of range");
    constexpr bool odd_power = Ratio::num % 2 != 0;
    return odd_power && numeric::less_than(x, Real{0}) ? -magnitude : magnitude;
}

/** Scale by \f$s=\max |x_i|\f$ to evaluate \f$s\sqrt{\sum_i (x_i/s)^2}\f$. */
template <math::floating_point... Values> constexpr long double norm_value(Values... values)
{
    if consteval
    {
        const auto scale = std::max({numeric::absolute_value(values)...});
        if (numeric::zero(scale))
        {
            return 0;
        }
        const auto square = [scale](long double x) { return (x / scale) * (x / scale); };
        return scale * positive_power<std::ratio<1, 2>>((square(values) + ...));
    }
    return std::hypot(values...);
}
} // namespace detail

/** Absolute magnitude \f$|x|U\f$ in the original unit. */
template <units::unit_type U, math::floating_point R> [[nodiscard]] constexpr auto abs(const quantity<U, R> &x)
{
    constexpr quantity<U, R> zero{};
    const bool is_zero = x == zero;
    if (is_zero)
    {
        return zero;
    }
    return x < zero ? -x : x;
}

/** Raise both magnitude and unit to the same rational power \f$(xU)^{P/Q}\f$. */
template <int P, int Q = 1, units::unit_type U, math::floating_point R>
    requires(Q != 0)
[[nodiscard]] constexpr auto pow(const quantity<U, R> &x)
{
    using result_unit = units::power<detail::magnitude_unit<U>, P, Q>;
    return quantity<result_unit, R>{detail::power_value<std::ratio<P, Q>>(x.value())};
}

/** Nth root \f$x^{1/N}\f$. */
template <int N, units::unit_type U, math::floating_point R>
    requires(N != 0)
[[nodiscard]] constexpr auto root(const quantity<U, R> &x)
{
    return pow<1, N>(x);
}

/** Square \f$x^2\f$. */
template <units::unit_type U, math::floating_point R> [[nodiscard]] constexpr auto squared(const quantity<U, R> &x)
{
    return pow<2>(x);
}

/** Cube \f$x^3\f$. */
template <units::unit_type U, math::floating_point R> [[nodiscard]] constexpr auto cubed(const quantity<U, R> &x)
{
    return pow<3>(x);
}

/** Reciprocal \f$1/x\f$. */
template <units::unit_type U, math::floating_point R> [[nodiscard]] constexpr auto inverse(const quantity<U, R> &x)
{
    return pow<-1>(x);
}

/** Square root \f$\sqrt{x}\f$. */
template <units::unit_type U, math::floating_point R> [[nodiscard]] constexpr auto sqrt(const quantity<U, R> &x)
{
    return root<2>(x);
}

/** Cube root \f$\sqrt[3]{x}\f$. */
template <units::unit_type U, math::floating_point R> [[nodiscard]] constexpr auto cbrt(const quantity<U, R> &x)
{
    return root<3>(x);
}

/** Euclidean length \f$\sqrt{x^2+y^2+z^2}\f$ in the first unit, with z optional. */
template <units::unit_type U, math::floating_point R, units::unit_type... V, math::floating_point... S>
    requires(sizeof...(V) == 1 || sizeof...(V) == 2) && (dimensions::same_dimension<U, V> && ...)
[[nodiscard]] constexpr auto hypot(const quantity<U, R> &x, const quantity<V, S> &...rest)
{
    using common = quantity<detail::magnitude_unit<U>, long double>;
    const auto length = detail::norm_value(common{x}.value(), common{rest}.value()...);
    return common{length}.template convert<U, std::common_type_t<R, S...>>();
}

/** Smaller of two compatible quantities in the first unit. */
template <units::unit_type A, math::floating_point X, units::unit_type B, math::floating_point Y>
    requires dimensions::same_dimension<A, B>
[[nodiscard]] constexpr auto min(const quantity<A, X> &a, const quantity<B, Y> &b)
{
    using result = quantity<A, std::common_type_t<X, Y>>;
    return b < a ? result{b} : result{a};
}

/** Larger of two compatible quantities in the first unit. */
template <units::unit_type A, math::floating_point X, units::unit_type B, math::floating_point Y>
    requires dimensions::same_dimension<A, B>
[[nodiscard]] constexpr auto max(const quantity<A, X> &a, const quantity<B, Y> &b)
{
    using result = quantity<A, std::common_type_t<X, Y>>;
    return a < b ? result{b} : result{a};
}

/** Restrict x to the closed interval \f$[l,h]\f$, comparing bounds before conversion. */
template <units::unit_type A, math::floating_point X, units::unit_type B, math::floating_point Y, units::unit_type C,
          math::floating_point Z>
    requires dimensions::same_dimension<A, B> && dimensions::same_dimension<A, C>
[[nodiscard]] constexpr auto clamp(const quantity<A, X> &x, const quantity<B, Y> &lower, const quantity<C, Z> &upper)
{
    using result = quantity<A, std::common_type_t<X, Y, Z>>;
    const bool ordered = lower <= upper;
    throw_if(!ordered, "Quantity bounds require lower <= upper");
    const bool below_lower = x < lower;
    if (below_lower)
    {
        return result{lower};
    }
    return upper < x ? result{upper} : result{x};
}
} // namespace astro
