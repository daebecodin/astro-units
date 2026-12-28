#pragma once

#include "quantity_concepts.h"
#include "math/throw_if.h"
#include "units/constants.h"

namespace astro
{
namespace detail
{
/** A tracer contributes zero. Negative or nonfinite contributions are invalid. */
template <gravity_source Source> constexpr void check_gravity_source(const Source &source)
{
    throw_if<std::domain_error>(!numeric::nonnegative_finite(source.value()),
                                "Mass and GM must be finite and nonnegative");
}

/** Reject overflow and loss of a nonzero source through underflow. */
constexpr long double checked_gravity_result(long double source, long double result)
{
    throw_if(numeric::underflowed(source, result), "Gravity conversion below representable precision");
    return numeric::checked_cast<long double>(result);
}

/** Preserve nominal GM directly. Derived mass units use \f$\mu=G M_{\rm kg}\f$. */
template <mass_quantity Mass> constexpr long double mass_to_gm(const Mass &mass)
{
    using unit = typename Mass::unit_type;
    if constexpr (units::named_mass<unit>)
    {
        return mass.value() * unit::descriptor.gm;
    }
    else
    {
        return mass.template convert<units::kilogram, long double>().value() * constants::G.value();
    }
}
} // namespace detail

/** Return \f$\mu=GM\f$ in m³/s². */
template <mass_quantity Mass> [[nodiscard]] constexpr auto gravitational_parameter(const Mass &mass)
{
    detail::check_gravity_source(mass);
    const auto mu = detail::mass_to_gm(mass);
    return meters_cubed_per_second_squared(detail::checked_gravity_result(mass.value(), mu));
}

/** A measured GM only needs unit conversion. */
template <gm_quantity GM> [[nodiscard]] constexpr auto gravitational_parameter(const GM &mu)
{
    detail::check_gravity_source(mu);
    return mu.template convert<units::meter_cubed_per_second_squared, long double>();
}
} // namespace astro
