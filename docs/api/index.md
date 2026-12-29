# API documentation

Everything is in the namespace `astro`. `astro_units.h` includes all of it except printing.

| Topic | Main calls |
|---|---|
| [Quantities](quantities.md) | `kilometers(5)`, `value()`, `si()`, `convert<>()`, `sqrt`, `hypot` |
| [Vectors and angles](vectors-and-angles.md) | `au(1, 0, 0)`, `cross`, `magnitude`, `degrees`, `sin`, `rotate` |
| [Unit systems](unit-systems.md) | `units::astronomical`, `units::normalized`, `restore` |
| [Printing](printing.md) | `std::format("{:.2f}", q)` |
| [Your own units](custom-units.md) | `units::length`, `length_quantity` |
| [Units and constants](units.md) | All supported units, `constants::solar_gm` |
| [Cheat sheet](cheat-sheet.md) | Everything on one page |

## Which header holds what

| Header | Content |
|---|---|
| [astro_units.h](https://github.com/daebecodin/astro-units/blob/main/include/astro_units.h) | Everything except printing |
| [units/quantity/quantity.h](https://github.com/daebecodin/astro-units/blob/main/include/units/quantity/quantity.h) | The class `quantity` and its arithmetic |
| [units/quantity/quantity_math.h](https://github.com/daebecodin/astro-units/blob/main/include/units/quantity/quantity_math.h) | Powers, roots, `hypot`, `min`, `max`, `clamp` |
| [units/quantity/quantity_vector_math.h](https://github.com/daebecodin/astro-units/blob/main/include/units/quantity/quantity_vector_math.h) | `dot`, `cross`, `magnitude`, `rotate` |
| [units/angle](https://github.com/daebecodin/astro-units/tree/main/include/units/angle) | Angles, angular rates, and `sin`, `cos`, `atan2` |
| [units/system](https://github.com/daebecodin/astro-units/tree/main/include/units/system) | Unit systems and normalization |
| [units/constants.h](https://github.com/daebecodin/astro-units/blob/main/include/units/constants.h) | Physical constants |
| [units/quantity/format.h](https://github.com/daebecodin/astro-units/blob/main/include/units/quantity/format.h) | Printing. Separate, because `<format>` takes long to compile |

## Errors

Mixing up dimensions is a compile error. Problems with the numbers throw at run time: dividing by zero, a conversion that
overflows or underflows, and an even root of a negative number.
