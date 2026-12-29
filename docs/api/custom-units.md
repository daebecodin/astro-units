# Your own units

A unit is a constant with a size and a symbol. The size of a length is in meters and that of a time in seconds:

```cpp
inline constexpr units::length lunar_distance{384'400'000, "LD"};

const auto far = au(1).convert<lunar_distance>();
```

The size of a mass is its $GM$ in m³/s², not its kilograms:

```cpp
inline constexpr units::mass moon_mass{4.9028e12L, "Mmoon"};
```

The symbol must be a string literal, because the unit only points to it.

## Accept every unit of one dimension

Use a concept in place of a type. This function takes meters, parsecs or your own unit:

```cpp
auto in_lunar_distances(length_quantity auto distance)
{
    return distance.template convert<lunar_distance>();
}
```

A call with a time then fails to compile, and the message names `length_quantity`. The other concepts are in
[quantity_concepts.h](https://github.com/daebecodin/astro-units/blob/main/include/units/quantity/quantity_concepts.h), such as `mass_quantity`, `time_quantity` and
`velocity_vector`. `gravity_source` accepts a mass or a $GM$.
