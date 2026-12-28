#pragma once

#include "angle.h"
#include "math/throw_if.h"
#include "units/quantity/quantity_concepts.h"
#include "units/quantity/unit_factory.h"

namespace astro
{
/** Angular displacement per time unit. Only the magnitude occupies storage. */
template <angle_unit A, unit_for<dimensions::time> T, math::floating_point R = double> class angular_rate
{
    R value_{};

  public:
    using value_type = R;
    using time_unit = T;
    static constexpr auto angular_unit = A;

    constexpr angular_rate() = default;
    explicit constexpr angular_rate(R value) : value_(value)
    {
    }
    [[nodiscard]] constexpr R value() const
    {
        return value_;
    }

    /** For full turns F and time scales s, ω₂ = ω₁ (F₂/F₁)(s₂/s₁). */
    template <angle_unit B, unit_for<dimensions::time> U, math::floating_point Real = R>
    [[nodiscard]] constexpr auto convert() const
    {
        constexpr auto factor = detail::angle_factor<A, B> * units::conversion_factor<U, T>();
        const auto scaled = value_ * factor;
        throw_if(numeric::underflowed(value_, scaled), "Angular rate below representable precision");
        return angular_rate<B, U, Real>{numeric::checked_cast<Real>(scaled)};
    }

    [[nodiscard]] constexpr R si() const
    {
        return convert<angle_unit::radian, units::second_t>().value();
    }

    [[nodiscard]] constexpr angular_rate operator-() const
    {
        return angular_rate{-value_};
    }

    template <angle_unit B, unit_for<dimensions::time> U, math::floating_point S>
    [[nodiscard]] constexpr auto operator+(angular_rate<B, U, S> other) const
    {
        using real = std::common_type_t<R, S>;
        return angular_rate<A, T, real>{value_ + other.template convert<A, T, real>().value()};
    }

    template <angle_unit B, unit_for<dimensions::time> U, math::floating_point S>
    [[nodiscard]] constexpr auto operator-(angular_rate<B, U, S> other) const
    {
        return *this + (-other);
    }

    template <math::arithmetic S> [[nodiscard]] constexpr auto operator*(S scale) const
    {
        return angular_rate<A, T, std::common_type_t<R, S>>{value_ * scale};
    }

    template <math::arithmetic S> [[nodiscard]] friend constexpr auto operator*(S scale, angular_rate rate)
    {
        return rate * scale;
    }

    template <math::arithmetic S> [[nodiscard]] constexpr auto operator/(S divisor) const
    {
        throw_if<std::domain_error>(numeric::zero(divisor), "Cannot divide an angular rate by zero");
        return angular_rate<A, T, std::common_type_t<R, S>>{value_ / divisor};
    }

    template <angle_unit B, unit_for<dimensions::time> U, math::floating_point S>
    [[nodiscard]] constexpr auto operator/(angular_rate<B, U, S> other) const
    {
        using real = std::common_type_t<R, S>;
        return dimensionless<real>{value_} / other.template convert<A, T, real>().value();
    }

    /** Angular displacement Δθ = ω Δt. */
    template <time_quantity Time> [[nodiscard]] constexpr auto operator*(const Time &time) const
    {
        using real = std::common_type_t<R, typename Time::value_type>;
        return angle<A, real>{value_ * time.template convert<T, real>().value()};
    }

    [[nodiscard]] friend constexpr auto operator*(const time_quantity auto &time, angular_rate rate)
    {
        return rate * time;
    }

    /** Elapsed time Δt = Δθ / ω. */
    template <angle_unit B, math::floating_point S>
    [[nodiscard]] friend constexpr auto operator/(angle<B, S> theta, angular_rate rate)
    {
        using real = std::common_type_t<R, S>;
        return quantity<T, real>{theta.template convert<A, real>().value()} / rate.value();
    }
};

/** Average angular rate Δθ / Δt. */
template <angle_unit A, math::floating_point R, time_quantity Time>
[[nodiscard]] constexpr auto operator/(angle<A, R> theta, const Time &time)
{
    using real = std::common_type_t<R, typename Time::value_type>;
    return angular_rate<A, typename Time::unit_type, real>{theta.value()} / time.value();
}

namespace detail
{
template <angle_unit A, unit_for<dimensions::time> U, math::arithmetic T> constexpr auto make_rate(T x)
{
    using real = numeric::floating_type<T>;
    return angular_rate<A, U, real>{static_cast<real>(x)};
}

/** Give a number the unit A per U, or convert an angular rate to it. */
template <angle_unit A, unit_for<dimensions::time> U> struct to_rate
{
    template <math::arithmetic T> [[nodiscard]] constexpr auto operator()(T value) const
    {
        return make_rate<A, U>(value);
    }

    template <angle_unit B, unit_for<dimensions::time> V, math::floating_point R>
    [[nodiscard]] constexpr auto operator()(angular_rate<B, V, R> value) const
    {
        return value.template convert<A, U>();
    }
};
} // namespace detail

/** Angular rates, such as degrees_per_day(1). */
inline constexpr detail::unit_factory<detail::to_rate<angle_unit::radian, units::second_t>> radians_per_second{};
inline constexpr detail::unit_factory<detail::to_rate<angle_unit::degree, units::second_t>> degrees_per_second{};
inline constexpr detail::unit_factory<detail::to_rate<angle_unit::radian, units::day_t>> radians_per_day{};
inline constexpr detail::unit_factory<detail::to_rate<angle_unit::degree, units::day_t>> degrees_per_day{};

/** Angular frequency ω = 2πf. */
template <frequency_quantity F> [[nodiscard]] constexpr auto angular_frequency(const F &f)
{
    return radians_per_second(detail::full_turn<angle_unit::radian, typename F::value_type> * f.si());
}

/** Cyclic frequency f = ω/(2π). */
template <angle_unit A, unit_for<dimensions::time> T, math::floating_point R>
[[nodiscard]] constexpr auto cyclic_frequency(angular_rate<A, T, R> omega)
{
    return quantity<units::hertz, R>{omega.si() / detail::full_turn<angle_unit::radian, R>};
}
} // namespace astro
