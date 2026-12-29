/** @file
 * Hohmann transfers from the orbit of the Earth: how much speed they need, and how long they take.
 */
#include "astro_units.h"
#include "plots/plotly.h"
#include "units/quantity/format.h"

#include <array>
#include <cmath>
#include <numbers>
#include <print>
#include <vector>

using namespace astro;

/// Both engine burns between two circular orbits around the Sun.
auto speed_change(length_quantity auto from, length_quantity auto to)
{
    const auto mu = constants::solar_gm;
    const auto sum = from + to;
    const auto leave = sqrt(mu / from) * (std::sqrt(2 * (to / sum).value()) - 1);
    const auto arrive = sqrt(mu / to) * (1 - std::sqrt(2 * (from / sum).value()));
    return kilometers_per_second(abs(leave) + abs(arrive));
}

/// Half the period of the ellipse that touches both orbits.
auto travel_time(length_quantity auto from, length_quantity auto to)
{
    return years(std::numbers::pi * sqrt(cubed((from + to) / 2) / constants::solar_gm));
}

int main()
{
    struct target
    {
        const char *name;
        double radius; // mean distance from the Sun in AU
    };
    constexpr std::array planets{target{"Venus", .723}, target{"Mars", 1.524}, target{"Jupiter", 5.203},
                                 target{"Saturn", 9.537}};

    const auto earth = au(1);
    std::vector<double> x, dv, t;
    for (const auto &[name, radius] : planets)
    {
        const auto orbit = au(radius);
        std::println("{:8} {:6.2f}   {:5.2f}", name, speed_change(earth, orbit), travel_time(earth, orbit));
        x.push_back(radius);
        dv.push_back(speed_change(earth, orbit).value());
        t.push_back(travel_time(earth, orbit).value());
    }

    std::vector<double> radii, speeds, durations;
    for (double radius = .4; radius < 31; radius *= 1.02)
    {
        radii.push_back(radius);
        speeds.push_back(speed_change(earth, au(radius)).value());
        durations.push_back(travel_time(earth, au(radius)).value());
    }

    const plots::style line{.width = 2}, marks{.marker = plots::marker::diamond, .marker_size = 5};
    const auto speed = plots::figure::xy()
                           .title("Hohmann transfers from 1 AU")
                           .line("Transfer", radii, speeds, line)
                           .scatter("Planets", x, dv, marks)
                           .logx()
                           .xlabel("")
                           .ylabel("Speed change (km/s)");
    const auto duration = plots::figure::xy()
                              .title("")
                              .line("Transfer", radii, durations, line)
                              .scatter("Planets", x, t, marks)
                              .loglog()
                              .xlabel("Radius of the target orbit (AU)")
                              .ylabel("Travel time (yr)");
    plots::plotly::save(plots::matrix({{speed}, {duration}}).sharex().legend(),
                        {.file = "transfer.html", .folder = "docs/plots", .window = {.hover = true}});
}
