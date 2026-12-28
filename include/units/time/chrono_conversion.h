#pragma once

#include "units/quantity/quantity_factories.h"

#include <chrono>
#include <type_traits>

namespace astro
{
/** Return a floating-point chrono duration in seconds. */
template <units::unit_type Unit, math::floating_point Real>
    requires dimensions::same_dimension<Unit, dimensions::time>
[[nodiscard]] constexpr auto to_chrono(const quantity<Unit, Real> &time)
{
    return std::chrono::duration<Real>{time.si()};
}

/** Convert chrono ticks to physical seconds without integral truncation. */
template <math::arithmetic Rep, typename Period>
[[nodiscard]] constexpr auto from_chrono(std::chrono::duration<Rep, Period> time)
{
    using real = numeric::floating_type<Rep>;
    const auto elapsed = std::chrono::duration<long double>{time}.count();
    return seconds(numeric::checked_cast<real>(elapsed));
}
} // namespace astro
