/** @file
 * Weigh the black hole in the center of the Milky Way with the orbit of the star S2.
 * The measurements are from GRAVITY Collaboration (2020), Table E.1.
 */
#include "astro_units.h"
#include "units/quantity/format.h"

#include <numbers>
#include <print>

int main()
{
    using namespace astro;

    const auto distance = parsecs(8246.7);         // from us to the black hole
    const auto apparent_size = arcseconds(.125058); // the semi-major axis on the sky
    const auto period = years(16.0455);
    const auto eccentricity = .884649;

    const auto a = au(distance * apparent_size.radians()); // small angle: size = distance x angle
    const auto mu = 4 * std::numbers::pi * std::numbers::pi * cubed(a) / squared(period);
    const auto mass = solar_masses(mu / constants::G);

    const auto closest = a * (1 - eccentricity);
    const auto speed = sqrt(mu * (2 / closest - 1 / a)); // vis-viva equation
    const auto horizon = 2 * mu / squared(constants::c);

    std::println("Semi-major axis   {:.1f}", a);
    std::println("Mass              {:.3e}", mass);
    std::println("Closest distance  {:.1f}", closest);
    std::println("Fastest speed     {:.0f}", kilometers_per_second(speed));
    std::println("Part of c         {:.4f}", (speed / constants::c).value());
    std::println("Event horizon     {:.3f}", au(horizon));
}
