#pragma once

#include "math/throw_if.h"
#include "units/quantity/quantity_vector.h"

#include <utility>

namespace units::detail
{
/** Reference magnitude \f$L_0^a M_0^b T_0^c\f$, keeping exponents separate. */
template <dimensions::dimension_type D>
constexpr binary_scale compound_scale(long double length, long double mass, long double time)
{
    const auto l = binary_power<typename D::length>(length);
    const auto m = binary_power<typename D::mass>(mass);
    const auto t = binary_power<typename D::time>(time);
    return multiply_scales(multiply_scales(l, m), t);
}

/** Convert \f$x_A s_A/s_B\f$ without first rounding a reciprocal or overflowing a product. */
template <math::floating_point R> constexpr R rescale(long double value, binary_scale from, binary_scale to)
{
    astro::throw_if(!numeric::finite(value), "Conversion requires a finite magnitude");
    if (from == to || numeric::zero(value))
    {
        return numeric::checked_cast<R>(value);
    }
    const auto magnitude = split_scale(numeric::absolute_value(value));
    const auto ratio = divide_scales(multiply_scales(magnitude, from), to);
    const auto result = compose_scale<R>(ratio);
    return numeric::positive(value) ? result : -result;
}
} // namespace units::detail

namespace astro
{
enum class unit_system_mode
{
    physical,
    numerical,
    normalized_physical
};

/** Reuse checked scale pairs across all particles without forming an intermediate ratio. */
class coordinate_conversion
{
    units::detail::binary_scale from_{1, 0}, to_{1, 0};

    friend struct unit_system;
    constexpr coordinate_conversion(units::detail::binary_scale from, units::detail::binary_scale to)
        : from_(from), to_(to)
    {
    }

  public:
    constexpr coordinate_conversion() = default;

    template <math::floating_point R> [[nodiscard]] constexpr R operator()(R value) const
    {
        return units::detail::rescale<R>(value, from_, to_);
    }

    template <detail::vector V>
        requires math::floating_point<detail::component_t<V>>
    [[nodiscard]] constexpr auto operator()(const V &value) const
    {
        return detail::map_vector(*this, value);
    }
};

struct coordinate_conversions
{
    coordinate_conversion length, mass, velocity;

    template <detail::vector V>
        requires math::floating_point<detail::component_t<V>>
    [[nodiscard]] constexpr auto position(const V &v) const
    {
        return length(v);
    }
};

/** Numerical coordinates are measured in multiples of the three reference scales. */
struct unit_system
{
    units::length length = units::meter;
    units::mass mass = units::kilogram;
    units::time time = units::second;
    unit_system_mode mode = unit_system_mode::physical;

    constexpr bool operator==(const unit_system &) const = default;

    [[nodiscard]] constexpr bool is_normalized() const
    {
        return mode != unit_system_mode::physical;
    }

    [[nodiscard]] constexpr bool has_physical_scale() const
    {
        return mode != unit_system_mode::numerical;
    }

  private:
    constexpr void require_physical() const
    {
        throw_if(!has_physical_scale() || !units::physical_unit(length) || !units::physical_unit(mass) ||
                 !units::physical_unit(time),
                 "Physical conversions require positive finite named scales");
    }

    static constexpr long double convert_descriptor(long double value, long double from, long double to)
    {
        using namespace units::detail;
        return rescale<long double>(value, split_scale(checked_factor(from)), split_scale(to));
    }

    template <dimensions::dimension_type D> constexpr units::detail::binary_scale reference_scale() const
    {
        if constexpr (dimensions::is_dimensionless<D>)
        {
            return {1, 0};
        }
        require_physical();
        return units::detail::compound_scale<D>(length.meters, mass.si_scale(), time.seconds);
    }

    /** Named masses share G, so compare their GM values directly. */
    template <units::unit_type U> constexpr auto conversion_scales() const
    {
        using namespace units::detail;
        if constexpr (units::named_mass<U>)
        {
            require_physical();
            return std::pair{split_scale(U::descriptor.gm), split_scale(mass.gm)};
        }
        else
        {
            return std::pair{split_scale(U::scale), reference_scale<dimensions::dimension_of_t<U>>()};
        }
    }

  public:
    /** Numerical gravitational constant \f$G_*=\mu_0 T_0^2/L_0^3\f$. */
    template <math::floating_point R = double> [[nodiscard]] constexpr R G() const
    {
        if (!has_physical_scale())
        {
            return numeric::checked_cast<R>(units::detail::checked_factor(mass.gm));
        }
        const auto reference = reference_scale<dimensions::gravitational_parameter>();
        return units::detail::rescale<R>(mass.gm, {1, 0}, reference);
    }

    /** Match numerical frames exactly. Physical mass ratios use nominal GM directly. */
    [[nodiscard]] constexpr coordinate_conversions conversion_to(const unit_system &target) const
    {
        if (!has_physical_scale() || !target.has_physical_scale())
        {
            throw_if(*this != target, "Numerical subsystems require matching units");
            (void)G<long double>();
            return {};
        }
        require_physical();
        if (*this == target)
        {
            return {};
        }
        target.require_physical();
        using units::detail::divide_scales;
        using units::detail::split_scale;
        const auto from = split_scale(length.meters);
        const auto to = split_scale(target.length.meters);
        return {{from, to},
                {split_scale(mass.gm), split_scale(target.mass.gm)},
                {divide_scales(from, split_scale(time.seconds)), divide_scales(to, split_scale(target.time.seconds))}};
    }

    /** Physical GM is in SI. A numerical GM already uses the current frame. */
    template <math::floating_point R> [[nodiscard]] constexpr R mass_from_gm(long double value, bool physical) const
    {
        throw_if(!numeric::nonnegative_finite(value), "GM must be finite and nonnegative");
        if (physical)
        {
            require_physical();
        }
        const auto reference = physical ? mass.gm : G<long double>();
        return units::detail::rescale<R>(value, {1, 0}, units::detail::split_scale(reference));
    }

    /** SI magnitude of one simulation unit of dimension D. */
    template <dimensions::dimension_type D> [[nodiscard]] constexpr long double scale() const
    {
        return units::detail::compose_scale<long double>(reference_scale<D>());
    }

    /** Multiplier from a raw magnitude in U to simulation coordinates. */
    template <units::unit_type U> [[nodiscard]] constexpr long double factor_from() const
    {
        const auto [physical, simulation] = conversion_scales<U>();
        return units::detail::rescale<long double>(1, physical, simulation);
    }

    /** Multiplier from simulation coordinates to a raw magnitude in U. */
    template <units::unit_type U> [[nodiscard]] constexpr long double factor_to() const
    {
        const auto [physical, simulation] = conversion_scales<U>();
        return units::detail::rescale<long double>(1, simulation, physical);
    }

    template <const auto &Source> [[nodiscard]] constexpr auto factor_from() const
    {
        return factor_from<units::unit<Source>>();
    }

    template <const auto &Target> [[nodiscard]] constexpr auto factor_to() const
    {
        return factor_to<units::unit<Target>>();
    }

    /** Convert a quantity once, preserving its representation unless another is requested. */
    template <typename Target = void, units::unit_type U, math::floating_point R>
        requires(std::is_void_v<Target> || math::floating_point<Target>)
    [[nodiscard]] constexpr auto convert(const quantity<U, R> &input) const
    {
        using result = std::conditional_t<std::is_void_v<Target>, R, Target>;
        if constexpr (dimensions::is_dimensionless<U>)
        {
            return input.template convert<units::unity, result>().value();
        }
        const auto [physical, simulation] = conversion_scales<U>();
        return units::detail::rescale<result>(input.value(), physical, simulation);
    }

    /** Reconstruct a physical measurement \f$x_U=x_* Q_0/s_U\f$. */
    template <units::unit_type U, math::floating_point R> [[nodiscard]] constexpr auto restore(R value) const
    {
        const auto [physical, simulation] = conversion_scales<U>();
        return quantity<U, R>{units::detail::rescale<R>(value, simulation, physical)};
    }

    template <const auto &Target, math::floating_point R> [[nodiscard]] constexpr auto restore(R value) const
    {
        return restore<units::unit<Target>>(value);
    }

    /** Resolve one scale pair per vector, with checked conversion for every coordinate. */
    template <typename Target = void, physical_vector V>
        requires(std::is_void_v<Target> || math::floating_point<Target>)
    [[nodiscard]] constexpr auto convert(const V &v) const
    {
        using component = detail::component_t<V>;
        using result = std::conditional_t<std::is_void_v<Target>, typename component::value_type, Target>;
        if constexpr (dimensions::is_dimensionless<component>)
        {
            return detail::map_vector([this](auto x) { return convert<result>(x); }, v);
        }
        const auto scales = conversion_scales<typename component::unit_type>();
        return detail::map_vector(
            [scales](auto x) {
                const auto &[physical, simulation] = scales;
                return units::detail::rescale<result>(x.value(), physical, simulation);
            },
            v);
    }

    template <units::unit_type U, detail::vector V>
        requires math::floating_point<detail::component_t<V>>
    [[nodiscard]] constexpr auto restore(const V &v) const
    {
        using real = detail::component_t<V>;
        const auto scales = conversion_scales<U>();
        return detail::map_vector(
            [scales](real x) {
                const auto &[physical, simulation] = scales;
                return quantity<U, real>{units::detail::rescale<real>(x, simulation, physical)};
            },
            v);
    }

    template <const auto &Target, detail::vector V>
        requires math::floating_point<detail::component_t<V>>
    [[nodiscard]] constexpr auto restore(const V &v) const
    {
        return restore<units::unit<Target>>(v);
    }

    template <typename Rep, typename Period>
    [[nodiscard]] constexpr auto convert(std::chrono::duration<Rep, Period> value) const
    {
        using real = std::common_type_t<Rep, double>;
        const auto elapsed = std::chrono::duration<long double>{value}.count();
        return convert<real>(quantity<units::second_t, long double>{elapsed});
    }

    [[nodiscard]] constexpr long double convert(long double value, units::length source) const
    {
        require_physical();
        return convert_descriptor(value, source.meters, length.meters);
    }

    [[nodiscard]] constexpr long double convert(long double value, units::mass source) const
    {
        require_physical();
        return convert_descriptor(value, source.gm, mass.gm);
    }
};
} // namespace astro

namespace units
{
using astro::unit_system;
using astro::unit_system_mode;

inline constexpr unit_system si{};
inline constexpr unit_system astronomical{au, solar_mass, year};
inline constexpr unit_system galactic{kiloparsec, solar_mass, megayear};

/** Pure numerical coordinates have no physical reference scales. */
[[nodiscard]] constexpr unit_system normalized(long double G = 1)
{
    return {{1, {}}, {detail::checked_factor(G), {}}, {1, {}}, unit_system_mode::numerical};
}
} // namespace units
