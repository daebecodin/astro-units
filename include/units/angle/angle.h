#pragma once

#include "math/numeric/angle_unit.h"
#include "math/throw_if.h"
#include "units/quantity/quantity.h"
#include "units/quantity/unit_factory.h"

#include <compare>
#include <numbers>
#include <type_traits>

namespace astro
{
/** An angle preserves its original unit and complete revolutions. */
template <angle_unit Unit, math::floating_point Real = double> class angle
{
    Real value_{};

  public:
    using value_type = Real;
    static constexpr auto unit = Unit;

    constexpr angle() = default;
    explicit constexpr angle(Real value) : value_(value)
    {
    }
    [[nodiscard]] constexpr Real value() const
    {
        return value_;
    }

    /** Convert via turns, \f$x_B=x_A T_B/T_A\f$. */
    template <angle_unit Target, math::floating_point R = Real> [[nodiscard]] constexpr auto convert() const
    {
        constexpr auto factor = detail::angle_factor<Unit, Target>;
        const auto scaled = value_ * factor;
        throw_if(numeric::underflowed(value_, scaled), "Angle below representable precision");
        return angle<Target, R>{numeric::checked_cast<R>(scaled)};
    }

    [[nodiscard]] constexpr Real radians() const
    {
        return convert<angle_unit::radian>().value();
    }

    [[nodiscard]] constexpr angle operator+() const
    {
        return *this;
    }
    [[nodiscard]] constexpr angle operator-() const
    {
        return angle{-value_};
    }

    /** Addition preserves the left unit. */
    template <angle_unit U, math::floating_point R> [[nodiscard]] constexpr auto operator+(angle<U, R> rhs) const
    {
        using common = std::common_type_t<Real, R>;
        return angle<Unit, common>{value_ + rhs.template convert<Unit, common>().value()};
    }

    template <angle_unit U, math::floating_point R> [[nodiscard]] constexpr auto operator-(angle<U, R> rhs) const
    {
        return *this + (-rhs);
    }

    template <math::arithmetic Scalar> [[nodiscard]] constexpr auto operator*(Scalar scale) const
    {
        return angle<Unit, std::common_type_t<Real, Scalar>>{value_ * scale};
    }

    template <math::arithmetic Scalar> [[nodiscard]] friend constexpr auto operator*(Scalar scale, angle x)
    {
        return x * scale;
    }

    template <math::arithmetic Scalar> [[nodiscard]] constexpr auto operator/(Scalar divisor) const
    {
        throw_if<std::domain_error>(numeric::zero(divisor), "Cannot divide an angle by zero");
        return angle<Unit, std::common_type_t<Real, Scalar>>{value_ / divisor};
    }

    /** The ratio of angles is dimensionless. */
    template <angle_unit U, math::floating_point R> [[nodiscard]] constexpr auto operator/(angle<U, R> rhs) const
    {
        using common = std::common_type_t<Real, R>;
        const auto divisor = rhs.template convert<Unit, common>().value();
        return dimensionless<common>{value_} / divisor;
    }

    /** Compare in the coarser unit so both operand orders agree. */
    template <angle_unit U, math::floating_point R> [[nodiscard]] constexpr auto operator<=>(angle<U, R> rhs) const
    {
        using common = std::common_type_t<Real, R>;
        constexpr auto target = detail::full_turn<Unit, common> <= detail::full_turn<U, common> ? Unit : U;
        return convert<target, common>().value() <=> rhs.template convert<target, common>().value();
    }

    template <angle_unit U, math::floating_point R> [[nodiscard]] constexpr bool operator==(angle<U, R> rhs) const
    {
        return (*this <=> rhs) == 0;
    }
};

/** Orbital inputs accept raw radians or tagged angles. */
template <math::floating_point Real> struct angle_input
{
    Real radians{};

    constexpr angle_input() = default;
    constexpr angle_input(Real value) : radians(value)
    {
    }

    template <angle_unit U, math::floating_point R>
    constexpr angle_input(angle<U, R> value) : radians(value.template convert<angle_unit::radian, Real>().value())
    {
    }

    explicit constexpr operator Real() const
    {
        return radians;
    }
};

namespace detail
{
template <angle_unit Unit, math::arithmetic T> [[nodiscard]] constexpr auto make_angle(T value)
{
    using real = numeric::floating_type<T>;
    return angle<Unit, real>{static_cast<real>(value)};
}

/** Give a number the angle unit A, or convert an angle to it. */
template <angle_unit A> struct to_angle
{
    template <math::arithmetic T> [[nodiscard]] constexpr auto operator()(T value) const
    {
        return make_angle<A>(value);
    }

    template <angle_unit B, math::floating_point R> [[nodiscard]] constexpr auto operator()(angle<B, R> value) const
    {
        return value.template convert<A>();
    }
};
} // namespace detail

/** Tagged angles, such as degrees(23.4). */
inline constexpr detail::unit_factory<detail::to_angle<angle_unit::radian>> radians{};
inline constexpr detail::unit_factory<detail::to_angle<angle_unit::degree>> degrees{};
inline constexpr detail::unit_factory<detail::to_angle<angle_unit::arcminute>> arcminutes{};
inline constexpr detail::unit_factory<detail::to_angle<angle_unit::arcsecond>> arcseconds{};
} // namespace astro
