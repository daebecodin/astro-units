# Printing

```cpp
#include "units/quantity/format.h"
```

The format applies to the number, and the unit follows after one space. Every format of a floating-point number works:

```cpp
std::println("{}", kilometers(5));                // 5 km
std::println("{:.3f}", au(1.52366));              // 1.524 AU
std::println("{:.1f}", au(1, 0, 0));              // (1.0, 0.0, 0.0) AU
std::println("{}", kilograms(3) * kilometers(2)); // 6000 kg m
```

| Quantity | Printed as |
|---|---|
| With a named unit | The stored number, without a conversion |
| Without a name, such as a product of units | The value in SI base units |
| A ratio, such as `kilometers(1) / meters(1)` | A plain number, here 1000 |

Include this header only where you print, because `<format>` takes long to compile.
