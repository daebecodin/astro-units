#pragma once

#include <numbers>

namespace astro::detail::constant_values
{
/** SI scales. The parsec is exactly 648000 / π astronomical units. */
inline constexpr long double G = 6.67430e-11L;
inline constexpr long double c = 299'792'458.0L;
inline constexpr long double au = 149'597'870'700.0L;
inline constexpr long double parsec = au * (648'000.0L / std::numbers::pi_v<long double>);

/** IAU 2015 B3 nominal GM in m³/s². These define mass units, not epoch-specific data. */
inline constexpr long double solar_gm = 1.3271244e20L;
inline constexpr long double earth_gm = 3.986004e14L;
inline constexpr long double jupiter_gm = 1.2668653e17L;
} // namespace astro::detail::constant_values
