# Welcome to astro-units

astro-units is a header-only **C++23** library for physical units in astronomy. A quantity is a number with a unit. Units
convert automatically, and an expression that mixes up dimensions does not compile. It has no dependencies.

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

## See what it can do

This figure shows how much speed a spacecraft needs to reach another orbit around the Sun, and how long it travels. The
program behind it is [Transfers between planets](research/transfers.md).

[Hohmann transfers from the orbit of the Earth](plots/transfer.html){ .plot .tall }

## Where to go next

| You want to | Read |
|---|---|
| Add it to your project | [Installation](quickstart/installation.md) |
| Learn it step by step | [Your first quantity](quickstart/first-quantity.md) |
| Look up a unit | [Units and constants](api/units.md) |
| Look up a call | [Cheat sheet](api/cheat-sheet.md) |

## Related projects

- [astro](https://daebecodin.github.io/astro/) simulates gravitational N-body systems and uses these units.
- [astro-plot](https://daebecodin.github.io/astro-plot/) draws the figures on this site.

## License

[MIT](https://github.com/daebecodin/astro-units/blob/main/LICENSE)
