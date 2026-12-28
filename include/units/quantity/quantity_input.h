#pragma once

#include "math/numeric/numerical.h"
#include "quantity_concepts.h"
#include "quantity_factories.h"
#include "units/system/unit_system.h"

#include <optional>

namespace astro
{
namespace detail
{
template <typename Q, typename Descriptor>
concept has_descriptor = requires {
    { Q::unit_type::descriptor } -> std::convertible_to<Descriptor>;
};
} // namespace detail

/** A plain number uses the batch units. A tagged value is converted on insertion. */
template <typename Descriptor> class quantity_input
{
    long double value_;
    std::optional<Descriptor> source_;

  public:
    constexpr quantity_input(long double value = 0) : value_(value)
    {
    }
    constexpr quantity_input(long double value, Descriptor source) : value_(value), source_(source)
    {
    }

    /** Preserve the original descriptor so nominal mass ratios use GM directly. */
    template <quantity_of<Descriptor> Q>
        requires detail::has_descriptor<Q, Descriptor>
    constexpr quantity_input(const Q &input) : quantity_input(input.value(), Q::unit_type::descriptor)
    {
    }

    /** Derived units have no matching runtime descriptor. Retain their SI equivalent. */
    template <quantity_of<Descriptor> Q>
        requires(!detail::has_descriptor<Q, Descriptor> &&
                 (std::same_as<Descriptor, units::length> || std::same_as<Descriptor, units::mass>))
    constexpr quantity_input(const Q &input) : value_(detail::si_value(input))
    {
        if constexpr (std::same_as<Descriptor, units::length>)
        {
            source_ = units::meter;
        }
        else
        {
            source_ = units::kilogram;
        }
    }

    template <math::floating_point real> [[nodiscard]] constexpr real resolve(const unit_system &scales) const
    {
        /* A plain number has no source unit and is already in simulation units. */
        const auto in_scales = [&](const Descriptor &unit) { return scales.convert(value_, unit); };
        const auto result = source_.transform(in_scales).value_or(value_);
        return numeric::checked_cast<real>(result);
    }
};

using length_input = quantity_input<units::length>;
using mass_input = quantity_input<units::mass>;

/** A physical GM is stored in m³/s². A plain GM is already in simulation units. */
class gm_input
{
    long double value_;
    bool physical_;

  public:
    constexpr gm_input(long double value) : value_(value), physical_(false)
    {
    }

    template <gm_quantity GM>
    constexpr gm_input(const GM &mu)
        : value_(mu.template convert<units::meter_cubed_per_second_squared, long double>().value()), physical_(true)
    {
    }

    /** Physical mass ratio μ/μ₀ or numerical mass μ_sim/G_sim. */
    template <math::floating_point Real> [[nodiscard]] constexpr Real resolve_mass(const unit_system &scales) const
    {
        return scales.mass_from_gm<Real>(value_, physical_);
    }
};

/** Accept numerical coordinates or a vector with the required physical dimension. */
template <typename V, typename D>
concept coordinate_vector =
    detail::vector<V> && (math::arithmetic<detail::component_t<V>> || quantity_of<detail::component_t<V>, D>);

namespace detail
{
/** Extend planar coordinates into the XY plane. */
template <vector V> constexpr auto spatial_coordinates(const V &v)
{
    if constexpr (spatial<V>)
    {
        return v;
    }
    else
    {
        const auto &[x, y] = v;
        return vec3{x, y, component_t<V>{}};
    }
}

template <math::floating_point Real, vector V>
[[nodiscard]] constexpr vec3<Real> resolve_vector(const V &v, const unit_system &scales)
{
    if constexpr (physical_vector<V>)
    {
        return spatial_coordinates(scales.convert<Real>(v));
    }
    else
    {
        return spatial_coordinates(
            map_vector([](auto x) { return numeric::checked_cast<Real>(static_cast<long double>(x)); }, v));
    }
}
} // namespace detail

/** Reusable Cartesian inputs retain physical SI coordinates or raw simulation values. */
template <dimensions::dimension_type D>
    requires(dimensions::same_dimension<D, dimensions::length> || dimensions::same_dimension<D, dimensions::velocity>)
class vector_input
{
    vec3<long double> value_{};
    bool physical_{};

  public:
    constexpr vector_input() = default;

    template <coordinate_vector<D> V>
    constexpr vector_input(const V &v)
        : value_(detail::resolve_vector<long double>(v, units::si)), physical_(physical_vector<V>)
    {
    }

    template <math::floating_point Real> [[nodiscard]] constexpr vec3<Real> resolve(const unit_system &scales) const
    {
        if (!physical_)
        {
            return detail::resolve_vector<Real>(value_, scales);
        }
        using unit = std::conditional_t<dimensions::same_dimension<D, dimensions::length>, units::meter_t,
                                        units::meter_per_second>;
        return scales.convert<Real>(detail::make_quantity<unit>(value_));
    }
};

using position_input = vector_input<dimensions::length>;
using velocity_input = vector_input<dimensions::velocity>;

/** Physical durations are stored in seconds. Numerical times use the batch scale. */
struct time_input
{
    long double value;
    bool physical;

    constexpr time_input(long double t) : value(t), physical(false)
    {
    }

    template <typename Rep, typename Period>
    constexpr time_input(std::chrono::duration<Rep, Period> t)
        : value(std::chrono::duration<long double>{t}.count()), physical(true)
    {
    }

    template <units::unit_type Unit, math::floating_point Real>
        requires dimensions::same_dimension<Unit, dimensions::time>
    constexpr time_input(const quantity<Unit, Real> &t)
        : value(t.template convert<units::second, long double>().value()), physical(true)
    {
    }

    bool operator==(const time_input &) const = default;
};

/** Numerical inputs already use the simulation's units. */
template <math::floating_point real> [[nodiscard]] constexpr real resolve(real value, const unit_system &)
{
    return value;
}

/** Plain periods use batch time units. Tagged durations require physical units. */
template <math::floating_point real> [[nodiscard]] constexpr real resolve(time_input input, const unit_system &scales)
{
    const auto &[value, physical] = input;
    const auto time = physical ? scales.convert(std::chrono::duration<long double>{value}) : value;
    return numeric::checked_cast<real>(time);
}

/** Convert a tagged quantity before passing its numerical value to the solver. */
template <math::floating_point real, typename Descriptor>
[[nodiscard]] constexpr real resolve(const quantity_input<Descriptor> &value, const unit_system &scales)
{
    return value.template resolve<real>(scales);
}

/** Direct quantities and deferred inputs both resolve through the selected unit system. */
template <math::floating_point Real, physical_quantity Q>
    requires(length_quantity<Q> || mass_quantity<Q>)
[[nodiscard]] constexpr Real resolve(const Q &value, const unit_system &scales)
{
    return scales.convert<Real>(value);
}
} // namespace astro
