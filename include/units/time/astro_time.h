#pragma once

#include <chrono>
#include <ratio>

namespace astro
{
/** Floating-point durations preserve fractional steps. One Julian year is 365.25 days. */
using duration = std::chrono::duration<double>;
using julian_years = std::chrono::duration<double, std::ratio<31'557'600>>;
} // namespace astro
