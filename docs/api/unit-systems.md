# Unit systems

Simulations work with plain numbers. A `unit_system` holds one length, one mass and one time, and converts between
quantities and these numbers.

| System | Length | Mass | Time |
|---|---|---|---|
| `units::si` | m | kg | s |
| `units::astronomical` | AU | solar mass | year |
| `units::galactic` | kpc | solar mass | Myr |
| `units::custom(length, mass, time)` | Your choice | Your choice | Your choice |
| `units::normalized(...)` | Two of the three are yours, the third follows from G = 1 | | |

```cpp
auto scales = units::normalized(au(1), solar_masses(1)); // G = 1
double x = scales.convert(kilometers(149'597'870.7));    // 1
auto back = scales.restore<units::kilometer>(x);         // 149597870.7 km
```

## The gravitational constant

`system.G()` is the value of G in the units of the system:

$$
G_* = \frac{\mu_0 T_0^2}{L_0^3}
$$

Here $L_0$ and $T_0$ are the length and the time of the system, and $\mu_0$ is $G$ times its mass.

## Normalized units

With G = 1, two scales fix the third one:

| You choose | It calculates |
|---|---|
| A length and a mass | $T_0 = \sqrt{G_* L_0^3/\mu_0}$ |
| A length and a time | $\mu_0 = G_* L_0^3 / T_0^2$ |
| A mass and a time | $L_0 = \sqrt[3]{\mu_0 T_0^2 / G_*}$ |

`units::normalized()` without a length, mass or time has no physical scale at all. Such numbers cannot be converted back,
and trying to do so throws.
