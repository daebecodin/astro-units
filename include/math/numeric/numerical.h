#pragma once

#include "math/concepts.h"
#include "math/throw_if.h"

#include "math/vector/vec2.h"
#include "math/vector/vec3.h"

#include <algorithm>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <functional>
#include <limits>
#include <numbers>
#include <numeric>
#include <span>
#include <stdexcept>
#include <type_traits>

namespace astro::numeric
{
/** Exact equality, including for floating-point arguments. */
template <math::arithmetic real> constexpr bool equal_to(real first, real second)
{
    return std::equal_to<real>{}(first, second);
}

/** Strict ordering, first < second. */
template <math::arithmetic real> constexpr bool less_than(real first, real second)
{
    return std::less<real>{}(first, second);
}

/** Inclusive upper bound, first ≤ second. */
template <math::arithmetic real> constexpr bool less_than_or_equal(real first, real second)
{
    return std::less_equal<real>{}(first, second);
}

/** Strict ordering, first > second. */
template <math::arithmetic real> constexpr bool greater_than(real first, real second)
{
    return std::greater<real>{}(first, second);
}

/** Inclusive lower bound, first ≥ second. */
template <math::arithmetic real> constexpr bool greater_than_or_equal(real first, real second)
{
    return std::greater_equal<real>{}(first, second);
}

/** Both endpoints belong to [lower, upper]. */
template <math::arithmetic real> constexpr bool in_closed_range(real value, real lower, real upper)
{
    return greater_than_or_equal(value, lower) && less_than_or_equal(value, upper);
}

/** Exclude the upper endpoint of [lower, upper). */
template <math::arithmetic real> constexpr bool in_half_open_range(real value, real lower, real upper)
{
    return greater_than_or_equal(value, lower) && less_than(value, upper);
}

/** Exact zero, including negative zero. */
template <math::arithmetic real> constexpr bool zero(real value)
{
    return equal_to(value, real{0});
}

/** Exact comparison against zero. */
template <math::arithmetic real> constexpr bool nonzero(real value)
{
    return std::not_equal_to<real>{}(value, real{0});
}

/** Strictly greater than zero. */
template <math::arithmetic real> constexpr bool positive(real value)
{
    return greater_than(value, real{0});
}

/** Compare collection lengths. */
constexpr bool matching_sizes(std::size_t first, std::size_t second)
{
    return equal_to(first, second);
}

/** Reject infinities and NaNs, including during constant evaluation. Integers are always finite. */
template <math::arithmetic real> constexpr bool finite(real value)
{
    return std::isfinite(value);
}

/**
 * The floating-point type for calculations with a T: double for integers, otherwise T itself.
 * The functions in <cmath> follow the same rule, so days(5) and std::sqrt(5) both use double.
 */
template <math::arithmetic T> using floating_type = std::conditional_t<std::integral<T>, double, std::remove_cv_t<T>>;

/** Whether a calculation lost a nonzero value, because its result was too small to store. */
template <math::arithmetic Source, math::arithmetic Result>
[[nodiscard]] constexpr bool underflowed(Source source, Result result)
{
    return nonzero(source) && zero(result);
}

/** Guard unit conversions against overflow and loss of a nonzero value to zero. */
template <math::floating_point Target, math::floating_point Source>
[[nodiscard]] constexpr Target checked_cast(Source value)
{
    constexpr auto limit = std::numeric_limits<Target>::max();
    throw_if(!finite(value) || value > limit || value < -limit, "Value exceeds simulation precision");
    const auto result = static_cast<Target>(value);
    throw_if(underflowed(value, result), "Value below simulation precision");
    return result;
}

/** Finite and at least zero. */
template <math::arithmetic real> constexpr bool nonnegative_finite(real value)
{
    return greater_than_or_equal(value, real{0}) && finite(value);
}

/** Finite and strictly positive. */
template <math::arithmetic real> constexpr bool positive_finite(real value)
{
    return positive(value) && finite(value);
}

/** Every argument must be finite and strictly positive. */
template <typename... real>
    requires(math::arithmetic<real> && ...)
constexpr bool all_positive_finite(real... values)
{
    return (positive_finite(values) && ...);
}

/**
 * Absolute value for signed integers and floating-point values, usable in constant expressions.
 *
 * C++23 makes std::abs constexpr, but neither supported standard library implements that for
 * floating-point types yet. Once they do, the whole body can become std::abs(value).
 */
template <typename real>
    requires math::floating_point<real> || std::signed_integral<real>
constexpr real absolute_value(real value)
{
    if consteval
    {
        if (less_than(value, real{0}))
        {
            return -value;
        }

        /* Negative zero is not less than zero, so clear its sign here as std::abs does. */
        if (zero(value))
        {
            return real{0};
        }

        return value;
    }

    return std::abs(value);
}

/** Inverse square, 1 / x². */
template <math::floating_point real> constexpr real inv_square(real x)
{
    return real{1} / (x * x);
}

/** Compare both coordinates exactly. */
template <math::arithmetic real> constexpr bool equal_to(const vec2<real> &first, const vec2<real> &second)
{
    const auto &[ax, ay] = first;
    const auto &[bx, by] = second;
    return equal_to(ax, bx) && equal_to(ay, by);
}

/** Compare all three coordinates exactly. */
template <math::arithmetic real> constexpr bool equal_to(const vec3<real> &first, const vec3<real> &second)
{
    const auto &[ax, ay, az] = first;
    const auto &[bx, by, bz] = second;
    return equal_to(ax, bx) && equal_to(ay, by) && equal_to(az, bz);
}

/** Both coordinates must be zero. */
template <math::arithmetic real> constexpr bool zero(const vec2<real> &value)
{
    const auto &[x, y] = value;
    return zero(x) && zero(y);
}

/** All three coordinates must be zero. */
template <math::arithmetic real> constexpr bool zero(const vec3<real> &value)
{
    const auto &[x, y, z] = value;
    return zero(x) && zero(y) && zero(z);
}

/** At least one component differs from zero. */
template <math::arithmetic real> constexpr bool nonzero(const vec2<real> &value)
{
    const auto &[x, y] = value;
    return nonzero(x) || nonzero(y);
}

/** At least one component differs from zero. */
template <math::arithmetic real> constexpr bool nonzero(const vec3<real> &value)
{
    const auto &[x, y, z] = value;
    return nonzero(x) || nonzero(y) || nonzero(z);
}

/** Both coordinates must be finite. */
template <math::arithmetic real> constexpr bool finite(const vec2<real> &value)
{
    const auto &[x, y] = value;
    return finite(x) && finite(y);
}

/** All three coordinates must be finite. */
template <math::arithmetic real> constexpr bool finite(const vec3<real> &value)
{
    const auto &[x, y, z] = value;
    return finite(x) && finite(y) && finite(z);
}

/** Wrap a coordinate into the positive interval [0, full_turn). */
template <math::floating_point real> constexpr real wrap_positive_turn(real value, real full_turn)
{
    real wrapped{std::fmod(value, full_turn)};
    if (less_than(wrapped, real{0}))
    {
        wrapped += full_turn;
    }

    if (equal_to(wrapped, full_turn) || zero(wrapped))
    {
        return real{0};
    }

    return wrapped;
}

/** Wrap radians into [0, 2π). */
template <math::floating_point real> constexpr real wrap_angle(real radians)
{
    return wrap_positive_turn(radians, real{2} * std::numbers::pi_v<real>);
}

/** A tolerance of `count` machine epsilons, for values near one. */
template <math::floating_point real> [[nodiscard]] constexpr real roundoff(int count) noexcept
{
    return static_cast<real>(count) * std::numeric_limits<real>::epsilon();
}

/** The same tolerance scaled to the larger of two values, count · ε · max(|a|, |b|). */
template <math::floating_point real>
[[nodiscard]] constexpr real relative_roundoff(real a, real b, int count) noexcept
{
    return roundoff<real>(count) * std::max(absolute_value(a), absolute_value(b));
}

/** Linear interpolation, a + t(b − a). */
template <math::floating_point real> constexpr real linear_interpolation(real a, real b, real t)
{
    return std::lerp(a, b, t);
}

/** Interpolate both components with the same t. */
template <math::floating_point real>
constexpr vec2<real> linear_interpolation(const vec2<real> &a, const vec2<real> &b, real t)
{
    const auto &[ax, ay] = a;
    const auto &[bx, by] = b;
    return {std::lerp(ax, bx, t), std::lerp(ay, by, t)};
}

/** Interpolate all three components with the same t. */
template <math::floating_point real>
constexpr vec3<real> linear_interpolation(const vec3<real> &a, const vec3<real> &b, real t)
{
    const auto &[ax, ay, az] = a;
    const auto &[bx, by, bz] = b;
    return {std::lerp(ax, bx, t), std::lerp(ay, by, t), std::lerp(az, bz, t)};
}

namespace detail
{
template <math::floating_point real> constexpr void check_root_value(real value)
{
    throw_if<std::domain_error>(!finite(value), "Root function must return finite values");
}

/** Zero at either endpoint already gives a root. */
template <math::floating_point real> constexpr bool opposite_signs(real a, real b)
{
    return (positive(a) && less_than(b, real{0})) || (less_than(a, real{0}) && positive(b));
}

/** Require a finite ordered bracket, positive tolerance and nonzero iteration limit. */
template <math::floating_point real>
constexpr bool valid_bisection_inputs(real lower, real upper, real tolerance, std::size_t max_iterations)
{
    return finite(lower) && finite(upper) && less_than_or_equal(lower, upper) && positive_finite(tolerance) &&
           positive(max_iterations);
}

/** Stop at the requested tolerance or when the midpoint rounds to an endpoint. */
template <math::floating_point real>
constexpr bool bisection_converged(real lower, real midpoint, real upper, real tolerance)
{
    return less_than_or_equal(std::max(midpoint - lower, upper - midpoint), tolerance) || equal_to(midpoint, lower) ||
           equal_to(midpoint, upper);
}

template <math::floating_point real> constexpr real checked_sum(real sum, real value)
{
    throw_if(!finite(value), "Compensated summation requires finite values");

    real next{sum + value};
    throw_if<std::overflow_error>(!finite(next), "Compensated sum exceeds the floating-point range");
    return next;
}

template <math::floating_point real>
constexpr void narrow_bracket(real &lower, real &upper, real &lower_value, real midpoint, real middle_value)
{
    if (opposite_signs(lower_value, middle_value))
    {
        upper = midpoint;
    }
    else
    {
        lower = midpoint;
        lower_value = middle_value;
    }
}

template <math::floating_point real, typename Function>
constexpr bool bisect_once(Function &function, real &lower, real &upper, real &lower_value, real tolerance,
                           real midpoint)
{
    if (bisection_converged(lower, midpoint, upper, tolerance))
    {
        return true;
    }

    real middle_value{static_cast<real>(std::invoke(function, midpoint))};
    check_root_value(middle_value);
    if (zero(middle_value))
    {
        return true;
    }
    narrow_bracket(lower, upper, lower_value, midpoint, middle_value);
    return false;
}

template <math::floating_point real, typename Function>
constexpr real bisect(Function &function, real lower, real upper, real lower_value, real tolerance,
                      std::size_t max_iterations)
{
    for (std::size_t i = 0; i < max_iterations; ++i)
    {
        real midpoint{std::midpoint(lower, upper)};
        if (bisect_once(function, lower, upper, lower_value, tolerance, midpoint))
        {
            return midpoint;
        }
    }

    real midpoint{std::midpoint(lower, upper)};
    if (bisection_converged(lower, midpoint, upper, tolerance))
    {
        return midpoint;
    }

    throw std::runtime_error("Bisection iteration limit reached");
}

template <math::floating_point real, typename Function>
constexpr real bracketed_root(Function &function, real lower, real upper, real lower_value, real upper_value,
                              real tolerance, std::size_t max_iterations)
{
    if (zero(lower_value))
    {
        return lower;
    }
    if (zero(upper_value))
    {
        return upper;
    }
    throw_if(!opposite_signs(lower_value, upper_value), "Bisection endpoints must bracket a root");
    return bisect(function, lower, upper, lower_value, tolerance, max_iterations);
}

/** Neumaier correction retains low-order bits lost in addition. */
template <math::floating_point real> constexpr void compensated_add(real value, real &sum, real &correction)
{
    const real next = checked_sum(sum, value);

    if (greater_than_or_equal(absolute_value(sum), absolute_value(value)))
    {
        correction += (sum - next) + value;
    }
    else
    {
        correction += (value - next) + sum;
    }

    sum = next;
}
} // namespace detail

/** Default limit for bisection. Each step halves the bracket. */
inline constexpr std::size_t default_bisection_steps = 200;

/**
 * Bisect a continuous function with a sign change or an endpoint root.
 * Reject non-finite values and throw if the iteration limit is reached.
 */
template <typename real, typename function_type>
    requires math::floating_point<real> && std::invocable<function_type &, real> &&
             std::convertible_to<std::invoke_result_t<function_type &, real>, real>
constexpr real bisection(function_type &&function, real lower, real upper, real tolerance,
                         std::size_t max_iterations = default_bisection_steps)
{
    throw_if(!detail::valid_bisection_inputs(lower, upper, tolerance, max_iterations),
             "Invalid bisection bracket or settings");

    real lower_value{static_cast<real>(std::invoke(function, lower))};
    real upper_value{static_cast<real>(std::invoke(function, upper))};
    detail::check_root_value(lower_value);
    detail::check_root_value(upper_value);

    return detail::bracketed_root(function, lower, upper, lower_value, upper_value, tolerance, max_iterations);
}

/** Neumaier sum with a correction for roundoff. */
template <math::floating_point real> constexpr real compensated_sum(std::span<const real> values)
{
    real sum{};
    real correction{};
    for (real value : values)
    {
        detail::compensated_add(value, sum, correction);
    }

    return sum + correction;
}
} // namespace astro::numeric
