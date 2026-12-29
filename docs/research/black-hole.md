# Weighing a black hole

**How heavy is the black hole in the center of the Milky Way?**

The star S2 orbits it once in 16 years. The size of the orbit and the period give the mass, through Kepler's third law:

$$
M = \frac{4\pi^2 a^3}{G P^2}
$$

## Measurements

These are the values of the GRAVITY Collaboration (2020), Table E.1:

| Quantity | Value |
|---|---|
| Semi-major axis on the sky | 125.058 milliarcseconds |
| Period | 16.0455 years |
| Distance to us | 8246.7 pc |
| Eccentricity | 0.884649 |

## Calculation

An angle times a distance is a length, if the angle is small and in radians. The library converts arcseconds, parsecs and
years on its own:

```cpp
const auto a = au(distance * apparent_size.radians());
const auto mu = 4 * std::numbers::pi * std::numbers::pi * cubed(a) / squared(period);
const auto mass = solar_masses(mu / constants::G);
```

## Result

```
Semi-major axis   1031.3 AU
Mass              4.261e+06 Msun
Closest distance  119.0 AU
Fastest speed     7738 km/s
Part of c         0.0258
Event horizon     0.084 AU
```

The black hole has 4.26 million solar masses, the same as in the paper. This is a check of the calculation and not a new
measurement, because the paper fits the mass to the same orbit.

At its closest point, S2 moves with 2.6 % of the speed of light. Kepler's laws are then no longer exact. The paper reports
a slow turn of the orbit that agrees with general relativity.

??? example "The program"

    ```cpp title="docs/examples/black_hole.cpp"
    --8<-- "docs/examples/black_hole.cpp"
    ```

## Reading

- GRAVITY Collaboration, [Detection of the Schwarzschild precession in the orbit of the star S2](https://arxiv.org/abs/2004.07187), 2020.
