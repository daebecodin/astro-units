# Your first quantity

The examples assume these lines:

```cpp
#include "astro_units.h"
#include "units/quantity/format.h"   // only for printing
using namespace astro;
```

## Give a number a unit

Each unit is a function. It returns a quantity that keeps the number exactly as you wrote it:

```cpp
const auto distance = kilometers(384'400);
const auto duration = days(3);
```

## Calculate

The unit of the result follows from the calculation:

```cpp
const auto speed = distance / duration;                 // a length over a time
std::println("{:.2f}", kilometers_per_second(speed));   // 1.48 km/s
```

The same function that makes a quantity also converts one. Here, `kilometers_per_second` turns kilometers per day into
kilometers per second.

## Let the compiler check you

```cpp
const auto wrong = distance + duration;   // ERROR: a length and a time
const auto area = meters(distance * distance);   // ERROR: an area is not a length
```

These lines do not compile, so the mistake never reaches a running program.

## Get the number back

```cpp
double stored = distance.value();         // 384400, in kilometers
double si = distance.si();                // 384400000, in SI units
double ratio = distance / meters(1);      // a ratio is a plain number
```

Use `value()` only at the edge of your program, for example to write a file or to draw a figure. As long as a number
keeps its unit, it is checked.

## Where to go from here

- [Quantities](../api/quantities.md): calculating, comparing and rounding.
- [Vectors and angles](../api/vectors-and-angles.md): positions, velocities and rotations.
- [Unit systems](../api/unit-systems.md): plain numbers for a simulation, and back.
- [Research](../research/index.md): two complete calculations.
