# Cheat sheet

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
