#pragma once

#include "unit_system.h"

namespace units
{
/** SI energies and angular momenta can exceed float even for ordinary stellar orbits. */
template <typename R> using output_real = std::common_type_t<R, double>;

template <units::unit_type U, math::floating_point R> constexpr auto restore(const unit_system &scales, R x)
{
    return scales.restore<U>(static_cast<output_real<R>>(x));
}

template <units::unit_type U, math::floating_point R>
constexpr auto restore(const unit_system &scales, const astro::vec3<R> &v)
{
    if constexpr (std::same_as<R, float>)
    {
        const auto &[x, y, z] = v;
        return scales.restore<U>(astro::vec3<double>{x, y, z});
    }
    else
    {
        return scales.restore<U>(v);
    }
}
} // namespace units
