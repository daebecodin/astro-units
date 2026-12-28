#pragma once

#include "math/numeric/numerical.h"
#include "math/throw_if.h"
#include "units/units.h"

#include <compare>
#include <limits>
#include <stdexcept>
#include <type_traits>

namespace astro
{
namespace detail
{
template <typename T> inline constexpr bool is_quantity = false;
}

template <typename T>
concept physical_quantity = detail::is_quantity<std::remove_cvref_t<T>>;

/** The destination must cover both the precision and exponent range of the source. */
template <typename From, typename To>
concept widening_representation = math::floating_point<From> && math::floating_point<To> &&
                                  std::numeric_limits<To>::digits >= std::numeric_limits<From>::digits &&
                                  std::numeric_limits<To>::max_exponent >= std::numeric_limits<From>::max_exponent &&
                                  std::numeric_limits<To>::min_exponent <= std::numeric_limits<From>::min_exponent;

namespace detail
{
/** Compare positive magnitudes without materializing an overflowing scale ratio. */
constexpr std::partial_ordering compare_products(long double a, long double sa, long double b, long double sb)
{
    using units::detail::split_scale;
    const auto [left, left_exponent] = multiply_scales(split_scale(a), split_scale(sa));
    const auto [right, right_exponent] = multiply_scales(split_scale(b), split_scale(sb));
    if (numeric::equal_to(left_exponent, right_exponent))
    {
        return left <=> right;
    }
    return left_exponent <=> right_exponent;
}

/** Both operand orders use the same finer unit. Nonfinite values retain IEEE ordering. */
template <units::unit_type Fine, units::unit_type Coarse>
constexpr std::partial_ordering compare_magnitudes(long double a, long double b)
{
    if (!numeric::finite(a) || !numeric::finite(b) || numeric::zero(a) || numeric::zero(b))
    {
        return a <=> b;
    }

    constexpr auto limit = std::numeric_limits<long double>::max();
    constexpr bool ratio_fits = Fine::scale >= 1 || Coarse::scale <= limit * Fine::scale;
    if constexpr (ratio_fits)
    {
        constexpr auto factor = units::conversion_factor<Coarse, Fine>();
        if (numeric::less_than(numeric::absolute_value(b), limit / factor))
        {
            return a <=> b * factor;
        }
    }

    if (numeric::positive(a) != numeric::positive(b))
    {
        return a <=> b;
    }
    if (numeric::positive(a))
    {
        return compare_products(a, Fine::scale, b, Coarse::scale);
    }
    return compare_products(-b, Coarse::scale, -a, Fine::scale);
}

/** Lets the formatters in format.h print nonfinite ratios, which value() rejects. */
struct stored_magnitude;
} // namespace detail

/**
 * @brief Physical quantity \f$Q = x U\f$ stored in its original unit.
 * The unit carries the scale. Physical bounds depend on the consuming calculation.
 */
template <units::unit_type Unit, math::floating_point Real = double> class quantity
{
    template <units::unit_type, math::floating_point> friend class quantity;
    friend struct detail::stored_magnitude;

    Real value_{};

    template <math::arithmetic Scalar> static constexpr void check_divisor(Scalar divisor)
    {
        throw_if<std::domain_error>(numeric::zero(divisor), "Cannot divide by a zero magnitude");
    }

    /** Preserve the original value when a compound assignment fails. */
    template <math::floating_point Result> constexpr quantity &assign(Result result, bool expect_nonzero = false)
    {
        throw_if(expect_nonzero && numeric::zero(result), "Quantity below representable precision");
        value_ = numeric::checked_cast<Real>(result);
        return *this;
    }

    template <math::floating_point TargetReal, math::floating_point Scale>
    [[nodiscard]] constexpr TargetReal scaled(Scale factor) const
    {
        using common = std::common_type_t<Real, TargetReal, Scale>;
        const auto result =
            numeric::checked_cast<TargetReal>(static_cast<common>(value_) * static_cast<common>(factor));
        throw_if(numeric::underflowed(value_, result), "Quantity below representable precision");
        return result;
    }

  public:
    using unit_type = Unit;
    using dimension_type = dimensions::dimension_of_t<Unit>;
    using value_type = Real;

    constexpr quantity() = default;
    explicit constexpr quantity(Real value) noexcept : value_(value)
    {
    }

    /** Implicit conversion preserves the representation's range and precision. */
    template <units::unit_type OtherUnit, math::floating_point OtherReal>
        requires dimensions::same_dimension<Unit, OtherUnit> && widening_representation<OtherReal, Real>
    constexpr quantity(const quantity<OtherUnit, OtherReal> &other) : quantity(other.template convert<Unit, Real>())
    {
    }

    /** Original magnitude for dimensional values, normalized ratio for dimensionless values. */
    [[nodiscard]] constexpr Real value() const
    {
        if constexpr (dimensions::is_dimensionless<Unit>)
        {
            return si();
        }
        return value_;
    }

    /** Only dimensionless ratios can implicitly become compatible floating-point scalars. */
    template <math::floating_point Target>
        requires dimensions::is_dimensionless<Unit> && widening_representation<Real, Target>
    [[nodiscard]] constexpr operator Target() const
    {
        return static_cast<Target>(value());
    }

    /** SI magnitude, \f$x_{\rm SI} = x s_U\f$. */
    [[nodiscard]] constexpr Real si() const
    {
        return scaled<Real>(Unit::scale);
    }

    /** Convert to a compatible unit, \f$x_V = x_U s_U / s_V\f$. */
    template <units::unit_type TargetUnit, math::floating_point TargetReal = Real>
        requires dimensions::same_dimension<Unit, TargetUnit>
    [[nodiscard]] constexpr quantity<TargetUnit, TargetReal> convert() const
    {
        constexpr auto factor = units::conversion_factor<Unit, TargetUnit>();
        return quantity<TargetUnit, TargetReal>{scaled<TargetReal>(factor)};
    }

    /** Select a named destination directly, e.g. convert<units::meter>(). */
    template <const auto &Target, math::floating_point TargetReal = Real>
        requires dimensions::same_dimension<Unit, decltype(Target)> && requires { typename units::unit<Target>; }
    [[nodiscard]] constexpr auto convert() const
    {
        return convert<units::unit<Target>, TargetReal>();
    }

    [[nodiscard]] constexpr quantity operator+() const noexcept
    {
        return *this;
    }
    [[nodiscard]] constexpr quantity operator-() const noexcept
    {
        return quantity{-value_};
    }

    /** Preserve the left unit, \f$x_A + x_B s_B/s_A\f$. */
    template <units::unit_type U, math::floating_point R>
        requires dimensions::same_dimension<Unit, U>
    [[nodiscard]] constexpr auto operator+(const quantity<U, R> &rhs) const
    {
        using common = std::common_type_t<Real, R>;
        return quantity<Unit, common>{value_ + rhs.template convert<Unit, common>().value_};
    }

    /** Preserve the left unit, \f$x_A - x_B s_B/s_A\f$. */
    template <units::unit_type U, math::floating_point R>
        requires dimensions::same_dimension<Unit, U>
    [[nodiscard]] constexpr auto operator-(const quantity<U, R> &rhs) const
    {
        using common = std::common_type_t<Real, R>;
        return quantity<Unit, common>{value_ - rhs.template convert<Unit, common>().value_};
    }

    /** A scalar and a normalized ratio add or subtract as ordinary numbers. */
    template <math::arithmetic Scalar>
        requires dimensions::is_dimensionless<Unit>
    [[nodiscard]] constexpr auto operator+(Scalar rhs) const
    {
        return value() + rhs;
    }

    template <math::arithmetic Scalar>
        requires dimensions::is_dimensionless<Unit>
    [[nodiscard]] friend constexpr auto operator+(Scalar lhs, const quantity &rhs)
    {
        return rhs + lhs;
    }

    template <math::arithmetic Scalar>
        requires dimensions::is_dimensionless<Unit>
    [[nodiscard]] constexpr auto operator-(Scalar rhs) const
    {
        return value() - rhs;
    }

    template <math::arithmetic Scalar>
        requires dimensions::is_dimensionless<Unit>
    [[nodiscard]] friend constexpr auto operator-(Scalar lhs, const quantity &rhs)
    {
        return lhs - rhs.value();
    }

    /** Apply a dimensionless multiplier once, preserving the physical operand's unit. */
    template <units::unit_type U, math::floating_point R>
    [[nodiscard]] constexpr auto operator*(const quantity<U, R> &rhs) const
    {
        if constexpr (dimensions::is_dimensionless<U>)
        {
            return *this * rhs.value();
        }
        else if constexpr (dimensions::is_dimensionless<Unit>)
        {
            return rhs * value();
        }
        else
        {
            using result = quantity<units::product_unit<Unit, U>, std::common_type_t<Real, R>>;
            return result{value_ * rhs.value_};
        }
    }

    /** The quotient unit retains its scale even when dimensions cancel. */
    template <units::unit_type U, math::floating_point R>
    [[nodiscard]] constexpr auto operator/(const quantity<U, R> &rhs) const
    {
        if constexpr (dimensions::is_dimensionless<U>)
        {
            return *this / rhs.value();
        }
        else if constexpr (dimensions::is_dimensionless<Unit>)
        {
            return value() / rhs;
        }
        else
        {
            check_divisor(rhs.value_);
            using result = quantity<units::quotient_unit<Unit, U>, std::common_type_t<Real, R>>;
            return result{value_ / rhs.value_};
        }
    }

    template <math::arithmetic Scalar> [[nodiscard]] constexpr auto operator*(Scalar rhs) const
    {
        return quantity<Unit, std::common_type_t<Real, Scalar>>{value_ * rhs};
    }

    template <math::arithmetic Scalar> [[nodiscard]] friend constexpr auto operator*(Scalar lhs, const quantity &rhs)
    {
        return rhs * lhs;
    }

    template <math::arithmetic Scalar> [[nodiscard]] constexpr auto operator/(Scalar rhs) const
    {
        check_divisor(rhs);
        return quantity<Unit, std::common_type_t<Real, Scalar>>{value_ / rhs};
    }

    template <math::arithmetic Scalar> [[nodiscard]] friend constexpr auto operator/(Scalar lhs, const quantity &rhs)
    {
        check_divisor(rhs.value_);
        using result = quantity<units::inverse<Unit>, std::common_type_t<Real, Scalar>>;
        return result{lhs / rhs.value_};
    }

    template <units::unit_type U, math::floating_point R>
        requires dimensions::same_dimension<Unit, U>
    constexpr quantity &operator+=(const quantity<U, R> &rhs)
    {
        return assign((*this + rhs).value_);
    }

    template <units::unit_type U, math::floating_point R>
        requires dimensions::same_dimension<Unit, U>
    constexpr quantity &operator-=(const quantity<U, R> &rhs)
    {
        return assign((*this - rhs).value_);
    }

    template <math::arithmetic Scalar> constexpr quantity &operator*=(Scalar rhs)
    {
        return assign(value_ * rhs, numeric::nonzero(value_) && numeric::nonzero(rhs));
    }

    template <math::arithmetic Scalar> constexpr quantity &operator/=(Scalar rhs)
    {
        check_divisor(rhs);
        return assign(value_ / rhs, numeric::nonzero(value_));
    }

    template <units::unit_type U, math::floating_point R>
        requires dimensions::is_dimensionless<U>
    constexpr quantity &operator*=(const quantity<U, R> &rhs)
    {
        return *this *= rhs.value();
    }

    template <units::unit_type U, math::floating_point R>
        requires dimensions::is_dimensionless<U>
    constexpr quantity &operator/=(const quantity<U, R> &rhs)
    {
        return *this /= rhs.value();
    }

    /** Compare scalars with the normalized ratio in either operand order. */
    template <math::arithmetic Scalar>
        requires dimensions::is_dimensionless<Unit>
    [[nodiscard]] constexpr std::partial_ordering operator<=>(Scalar rhs) const
    {
        using common = std::common_type_t<Real, Scalar>;
        return static_cast<common>(value()) <=> static_cast<common>(rhs);
    }

    template <math::arithmetic Scalar>
        requires dimensions::is_dimensionless<Unit>
    [[nodiscard]] constexpr bool operator==(Scalar rhs) const
    {
        return (*this <=> rhs) == 0;
    }

    /** Compare like dimensions without an implicit tolerance. */
    template <units::unit_type U, math::floating_point R>
        requires dimensions::same_dimension<Unit, U>
    [[nodiscard]] constexpr std::partial_ordering operator<=>(const quantity<U, R> &rhs) const
    {
        constexpr bool left_is_finer = Unit::scale <= U::scale;
        if constexpr (left_is_finer)
        {
            return detail::compare_magnitudes<Unit, U>(value_, rhs.value_);
        }
        else
        {
            return 0 <=> detail::compare_magnitudes<U, Unit>(rhs.value_, value_);
        }
    }

    template <units::unit_type U, math::floating_point R>
        requires dimensions::same_dimension<Unit, U>
    [[nodiscard]] constexpr bool operator==(const quantity<U, R> &rhs) const
    {
        return (*this <=> rhs) == 0;
    }
};

template <math::floating_point Real = double> using dimensionless = quantity<units::unity, Real>;

template <units::unit_type U, math::floating_point R> inline constexpr bool detail::is_quantity<quantity<U, R>> = true;

template <units::unit_type U, math::floating_point R>
inline constexpr bool math::enable_vector_component<quantity<U, R>> = true;

/** Match a physical quantity after removing references and cv qualifiers. */
template <typename T, typename D>
concept quantity_of = physical_quantity<T> && dimensions::same_dimension<T, D>;

/** Absolute tolerance in a compatible unit, \f$|a-b| \le \epsilon\f$. */
template <units::unit_type A, math::floating_point X, units::unit_type B, math::floating_point Y, units::unit_type T,
          math::floating_point Z>
    requires dimensions::same_dimension<A, B> && dimensions::same_dimension<A, T>
[[nodiscard]] constexpr bool approximately_equal(const quantity<A, X> &a, const quantity<B, Y> &b,
                                                 const quantity<T, Z> &tolerance)
{
    throw_if(!numeric::nonnegative_finite(tolerance.value()), "Absolute tolerance must be finite and nonnegative");
    using common = quantity<std::conditional_t<(A::scale <= B::scale), A, B>, long double>;
    const auto delta = common{a} - common{b};
    return delta >= -tolerance && delta <= tolerance;
}
} // namespace astro
