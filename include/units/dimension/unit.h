/** @file */
#pragma once

#include "dimension.h"
#include "math/numeric/numerical.h"
#include "math/throw_if.h"

#include <cmath>
#include <concepts>
#include <cstdint>
#include <limits>
#include <numeric>
#include <ratio>
#include <string_view>
#include <type_traits>

namespace units
{
}
namespace astro
{
namespace units = ::units;
}

namespace units
{
namespace dimensions = astro::dimensions;
namespace numeric = astro::numeric;
namespace math = astro::math;

/** A runtime measurement scale with a non-owning symbol and an SI equivalent. */
template <typename T>
concept unit_descriptor = dimensions::has_dimension<T> && requires(const T &value) {
    { value.si_scale() } -> math::floating_point;
    { value.symbol } -> std::convertible_to<std::string_view>;
};

/** Empty symbols are reserved for normalized simulation coordinates. */
template <unit_descriptor T> [[nodiscard]] constexpr bool physical_unit(const T &value)
{
    return !std::string_view(value.symbol).empty() && numeric::positive_finite(value.si_scale());
}

/**
 * @brief Name a unit by its constexpr descriptor without storing a scale per quantity.
 * @details One unit represents \f$s\f$ SI units, so \f$x_{SI}=x s\f$.
 */
template <const auto &Descriptor>
    requires(physical_unit(Descriptor))
struct unit
{
    using dimension_type = dimensions::dimension_of_t<decltype(Descriptor)>;
    static constexpr const auto &descriptor = Descriptor;
    static constexpr auto scale = Descriptor.si_scale();
    static constexpr std::string_view symbol = Descriptor.symbol;
};

/** Canonical unit for a dimensionless ratio with scale one. */
struct unity
{
    using dimension_type = dimensions::dimensionless;
    static constexpr long double scale = 1.0L;
    static constexpr std::string_view symbol = "1";
};

/** Static unit metadata used by quantities and compound units. */
template <typename T>
concept unit_type = dimensions::has_dimension<T> && requires {
    { T::symbol } -> std::convertible_to<std::string_view>;
    requires math::floating_point<std::remove_cv_t<decltype(T::scale)>>;
    requires numeric::positive_finite(T::scale);
};

namespace detail
{
template <typename T>
concept named_unit = requires {
    { T::descriptor } -> unit_descriptor;
};

// Scale validation

template <math::floating_point Real> [[nodiscard]] constexpr Real checked_factor(Real factor)
{
    astro::throw_if(!numeric::positive_finite(factor), "Unit conversion factor is out of range");
    return factor;
}

/** Include the lower boundary where rounding can still yield a subnormal. */
template <math::floating_point Real> constexpr bool valid_exponent(std::intmax_t exponent)
{
    using limits = std::numeric_limits<Real>;
    constexpr auto minimum = limits::min_exponent - limits::digits - 1;
    constexpr auto maximum = limits::max_exponent - 1;
    return numeric::in_closed_range<std::intmax_t>(exponent, minimum, maximum);
}

// Binary scale decomposition and reconstruction

/** Represent a positive scale as \f$m\,2^e\f$, with \f$1 \le m < 2\f$. */
struct binary_scale
{
    long double mantissa;
    std::intmax_t exponent;

    constexpr bool operator==(const binary_scale &) const = default;
};

constexpr binary_scale split_scale(long double value)
{
    if !consteval
    {
        int exponent{};
        const auto fraction = std::frexp(value, &exponent);
        return {2 * fraction, exponent - 1};
    }
    std::intmax_t exponent = 0;
    while (value >= 2)
    {
        value /= 2;
        ++exponent;
    }
    while (value < 1)
    {
        value *= 2;
        --exponent;
    }
    return {value, exponent};
}

/** Reconstruct \f$s = m\,2^e\f$ and check the destination precision. */
template <math::floating_point Real> constexpr Real compose_scale(binary_scale scale)
{
    auto [mantissa, exponent] = scale;
    astro::throw_if(!valid_exponent<Real>(exponent), "Unit power is out of range");

    if !consteval
    {
        const auto value = std::ldexp(mantissa, static_cast<int>(exponent));
        return checked_factor(numeric::checked_cast<Real>(value));
    }

    while (exponent > 0)
    {
        mantissa *= 2;
        --exponent;
    }
    while (exponent < 0)
    {
        mantissa /= 2;
        ++exponent;
    }
    return checked_factor(numeric::checked_cast<Real>(mantissa));
}

// Scale arithmetic

/** Normalize the reciprocal \f$(m\,2^e)^{-1} = (1/m)\,2^{-e}\f$. */
constexpr binary_scale inverse_scale(binary_scale scale)
{
    const auto [mantissa, exponent] = scale;
    const auto [inverse_mantissa, inverse_exponent] = split_scale(1 / mantissa);
    return {inverse_mantissa, inverse_exponent - exponent};
}

constexpr binary_scale multiply_scales(binary_scale a, binary_scale b)
{
    const auto [left, left_exponent] = a;
    const auto [right, right_exponent] = b;
    const auto product = left * right;
    const auto exponent = left_exponent + right_exponent;
    if (numeric::greater_than_or_equal(product, 2.0L))
    {
        return {product / 2, exponent + 1};
    }
    return {product, exponent};
}

/** Exponentiation by squaring keeps intermediate scales in normalized form. */
constexpr binary_scale integer_power(binary_scale base, std::intmax_t n)
{
    binary_scale result{1, 0};
    while (n > 0)
    {
        if (numeric::nonzero(n % 2))
        {
            result = multiply_scales(result, base);
        }
        n /= 2;
        base = multiply_scales(base, base);
    }
    return result;
}

constexpr bool smaller_scale(binary_scale a, binary_scale b)
{
    const auto [left, left_exponent] = a;
    const auto [right, right_exponent] = b;
    return left_exponent < right_exponent || (left_exponent == right_exponent && left < right);
}

// Roots and rational powers

constexpr bool has_unit_root_mantissa(long double mantissa, std::intmax_t remainder)
{
    return numeric::zero(remainder) && numeric::equal_to(mantissa, 1.0L);
}

/** Bisect the normalized root in [1, 2] until the midpoint rounds to an endpoint. */
constexpr long double bisect_root(binary_scale target, std::intmax_t degree)
{
    long double low = 1, high = 2;
    auto mid = std::midpoint(low, high);
    while (mid > low && mid < high)
    {
        const auto candidate = integer_power({mid, 0}, degree);
        if (smaller_scale(candidate, target))
        {
            low = mid;
        }
        else
        {
            high = mid;
        }
        mid = std::midpoint(low, high);
    }
    return high;
}

/** For \f$e = nq+r,\ 0 \le r < n\f$, compute \f$\sqrt[n]{m\,2^r}\,2^q\f$. */
constexpr binary_scale scale_root(binary_scale value, std::intmax_t degree)
{
    if (numeric::equal_to(degree, std::intmax_t{1}))
    {
        return value;
    }

    const auto [mantissa, exponent] = value;
    const auto remainder = (exponent % degree + degree) % degree;
    const auto root_exponent = (exponent - remainder) / degree;
    if (has_unit_root_mantissa(mantissa, remainder))
    {
        return {1, root_exponent};
    }

    const auto root = bisect_root({mantissa, remainder}, degree);
    return {root, root_exponent};
}

/** Compute \f$s^{p/q}\f$ at compile time, including negative powers. */
template <typename Ratio, math::floating_point Real> constexpr binary_scale binary_power(Real scale)
{
    if constexpr (Ratio::num == 0)
    {
        return {1, 0};
    }
    auto base = split_scale(checked_factor(scale));
    if constexpr (numeric::less_than(Ratio::num, std::intmax_t{0}))
    {
        base = inverse_scale(base);
    }

    constexpr auto numerator = numeric::absolute_value(Ratio::num);
    const auto powered = integer_power(base, numerator);
    return scale_root(powered, Ratio::den);
}

template <typename Ratio, math::floating_point Real> constexpr Real power_scale(Real scale)
{
    return compose_scale<Real>(binary_power<Ratio>(scale));
}

/** Divide before restoring the exponent so large common scales cancel. */
constexpr binary_scale divide_scales(binary_scale a, binary_scale b)
{
    const auto [left, le] = a;
    const auto [right, re] = b;
    const auto [ratio, adjustment] = split_scale(left / right);
    return {ratio, le - re + adjustment};
}
} // namespace detail

/** Product unit, \f$D = D_A D_B,\ s = s_A s_B\f$. */
template <unit_type A, unit_type B> struct product_unit
{
    using dimension_type = dimensions::multiply<dimensions::dimension_of_t<A>, dimensions::dimension_of_t<B>>;
    static constexpr auto scale = detail::checked_factor(A::scale * B::scale);
    static constexpr std::string_view symbol{};
};

/** Quotient unit, \f$D = D_A/D_B,\ s = s_A/s_B\f$. */
template <unit_type A, unit_type B> struct quotient_unit
{
    using dimension_type = dimensions::divide<dimensions::dimension_of_t<A>, dimensions::dimension_of_t<B>>;
    static constexpr auto scale = detail::checked_factor(A::scale / B::scale);
    static constexpr std::string_view symbol{};
};

/** Rational unit power, \f$D = D_A^{p/q},\ s = s_A^{p/q}\f$. */
template <unit_type A, int P, int Q = 1>
    requires(Q != 0)
struct power
{
    using dimension_type = dimensions::power<dimensions::dimension_of_t<A>, P, Q>;
    static constexpr auto scale = detail::power_scale<std::ratio<P, Q>>(A::scale);
    static constexpr std::string_view symbol{};
};

template <unit_type A> using inverse = power<A, -1>;

template <unit_type A> using squared = power<A, 2>;

template <unit_type A> using cubed = power<A, 3>;

template <unit_type A, int N> using root = power<A, 1, N>;

/** Scale for converting between like dimensions, \f$x_B=x_A(s_A/s_B)\f$. */
template <unit_descriptor From, unit_descriptor To>
    requires dimensions::same_dimension<From, To>
[[nodiscard]] constexpr auto conversion_factor(const From &from, const To &to)
{
    astro::throw_if(!physical_unit(from) || !physical_unit(to),
                    "Conversion requires named, positive finite unit scales");
    return detail::checked_factor(from.si_scale() / to.si_scale());
}

/** Conversion between compile-time units, including computed scales. */
template <unit_type From, unit_type To>
    requires dimensions::same_dimension<From, To>
[[nodiscard]] constexpr auto conversion_factor()
{
    if constexpr (detail::named_unit<From> && detail::named_unit<To>)
    {
        return conversion_factor(From::descriptor, To::descriptor);
    }
    else
    {
        return detail::checked_factor(From::scale / To::scale);
    }
}
} // namespace units
