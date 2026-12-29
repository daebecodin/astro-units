# astro-units

A header-only C++23 library for physical units in astronomy, with no dependencies. A quantity is a number with a unit. Units convert automatically, and an expression that mixes up dimensions does not compile.

```cpp
#include "astro_units.h"
#include "units/quantity/format.h"

#include <numbers>
#include <print>

int main()
{
    using namespace astro;

    const auto radius = au(1);
    const auto mu = constants::solar_gm;
    const auto speed = sqrt(mu / radius);
    const auto period = 2 * std::numbers::pi * sqrt(cubed(radius) / mu);

    std::println("{:.2f}", kilometers_per_second(speed)); // 29.78 km/s
    std::println("{:.2f}", days(period));                 // 365.26 day
}
```

## Features

- **Checked dimensions.** Adding a length to a time is a compile error.
- **Units for astronomy.** From meters to megaparsecs, and from kilograms to solar masses.
- **Vectors and angles.** `au(1, 0, 0)` is a position, and `sin` takes `degrees(90)`.
- **Unit systems.** Convert to and from SI, astronomical, galactic or your own simulation units.
- **Small values.** A quantity is as large as the number it stores, and works in `constexpr` code.
- **Checked numbers.** Dividing by zero throws, and so does a conversion that overflows or underflows.

## Cheat sheet

`astro_units.h` includes everything except printing, which needs `units/quantity/format.h`. The examples assume `using namespace astro;`.

```cpp
// Make a quantity
auto a = kilometers(5);              // stores a double, kilometers(5.0f) stores a float
quantity<units::kilometer_t> b{5.0}; // the same type, written out
auto r = au(1, 0, 0);                // a vec3 of lengths, two numbers make a vec2

// Convert
auto c = meters(a);                  // 5000 m
quantity<units::meter_t> d = a;      // 5000 m

// Calculate
auto sum = kilometers(1) + meters(500);                          // 1.5 km, in the unit on the left
auto speed = kilometers_per_second(kilometers(10) / seconds(2)); // 5 km/s
// kilometers(1) + seconds(1);       // ERROR: different dimensions
// kilometers(1) + 5;                // ERROR: 5 has no unit
// meters(a * a);                    // ERROR: an area is not a length

// Get the number
double stored = a.value();           // 5, in the unit of a
double si = a.si();                  // 5000, in SI units
double ratio = a / meters(1);        // 5000, a ratio converts by itself

// Compare
bool less = kilometers(1) < au(1);
bool close = approximately_equal(kilometers(1), meters(1001), meters(2));

// Math: abs, min, max, clamp, hypot, squared, cubed, inverse, sqrt, cbrt, root<N>, pow<P, Q>
auto side = kilometers(sqrt(squared(a)));       // 5 km
auto length = hypot(kilometers(3), meters(4000)); // 5 km

// Angles: sin, cos, tan, asin, acos, atan, atan2, wrap_positive, wrap_signed
double sine = sin(degrees(90));                 // 1
auto wrapped = wrap_positive(degrees(-90));     // 270 deg
auto rate = degrees(90) / days(2);              // 45 deg/day

// Vectors: dot, cross, magnitude, distance, normalize, project, rotate
auto v = kilometers_per_second(0, 30, 0);
auto momentum = cross(r, v);                    // per unit of mass
auto turned = rotate(r, vec3{0., 0., 1.}, degrees(90));

// Lists convert lazily, and collect() stores the result
std::vector samples{1.0, 2.0};
auto distances = collect(parsecs(samples));     // 1 pc, 2 pc

// std::chrono
auto delay = from_chrono(std::chrono::minutes{2}); // 120 s
auto timeout = to_chrono(hours(1.5));              // 5400 s

// Unit systems: units::si, units::astronomical, units::galactic, units::custom, units::normalized
auto scales = units::normalized(au(1), solar_masses(1)); // G = 1
double x = scales.convert(kilometers(149'597'870.7));    // 1
auto back = scales.restore<units::kilometer>(x);         // 149597870.7 km

// Print: the format applies to the number, and a result without a named unit prints in SI
std::println("{:.1f}", r);                      // (1.0, 0.0, 0.0) AU
std::println("{}", kilograms(3) * kilometers(2)); // 6000 kg m
```

Define your own unit, or accept any unit of one dimension:

```cpp
inline constexpr units::length lunar_distance{384'400'000, "LD"};

auto in_lunar_distances(length_quantity auto distance)
{
    return distance.template convert<lunar_distance>();
}
```

## Supported units

| Dimension | Functions |
|---|---|
| Length | `meters`, `kilometers`, `au`, `light_years`, `parsecs`, `kiloparsecs`, `megaparsecs` |
| Mass | `kilograms`, `earth_masses`, `jupiter_masses`, `solar_masses` |
| Time | `seconds`, `minutes`, `hours`, `days`, `years`, `megayears`, `gigayears` |
| Velocity | `meters_per_second`, `kilometers_per_second`, `au_per_year` |
| Acceleration | `meters_per_second_squared`, `kilometers_per_second_squared` |
| Gravitational parameter | `meters_cubed_per_second_squared`, `kilometers_cubed_per_second_squared`, `au_cubed_per_year_squared` |
| Energy | `joules`, `joules_per_kilogram` |
| Density and pressure | `kilograms_per_cubic_meter`, `pascals` |
| Angle | `radians`, `degrees`, `arcminutes`, `arcseconds` |
| Angular rate | `radians_per_second`, `degrees_per_second`, `radians_per_day`, `degrees_per_day` |

A year is a Julian year of 365.25 days. Multiply and divide quantities to get any other unit.

## Constants

These are quantities in `astro::constants`.

| Name | Meaning | Value |
|---|---|---|
| `G` | Gravitational constant | 6.67430e-11 m³/(kg·s²) |
| `c` | Speed of light | 299792458 m/s |
| `au` | Astronomical unit | 149597870700 m |
| `parsec`, `light_year` | Lengths in meters | 648000/π AU, `c` × 1 year |
| `julian_year` | Year in seconds | 31557600 s |
| `solar_gm` | GM of the Sun | 1.3271244e20 m³/s² |
| `earth_gm` | GM of the Earth | 3.986004e14 m³/s² |
| `jupiter_gm` | GM of Jupiter | 1.2668653e17 m³/s² |
| `solar_mass`, `earth_mass`, `jupiter_mass` | One mass unit | GM / `G` |

## Use it in your project

You need a C++23 compiler. Without a build system, add `include/` to your include path.

**CMake.** Add the repository as a subdirectory:

```cmake
add_subdirectory(astro-units)
target_link_libraries(my_app PRIVATE astro_units)
```

**Conan 2.** The package is not on ConanCenter, so create it once on each machine:

```sh
conan create . --build=missing
```

Then add `astro-units/0.1.0` to your `conanfile.txt`, or call `self.requires("astro-units/0.1.0")` in your `conanfile.py`:

```ini
[requires]
astro-units/0.1.0

[generators]
CMakeDeps
CMakeToolchain
```

```cmake
find_package(astro_units CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE astro_units)
```

The Conan profile needs `compiler.cppstd=23` or newer.

## Run the tests

This needs CMake 3.23 or newer and Conan 2.

```sh
conan install . --build=missing
cmake --preset conan-release
cmake --build --preset conan-release --parallel
ctest --preset conan-release --output-on-failure
```

## License

[MIT](LICENSE)
