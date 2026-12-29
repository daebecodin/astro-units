# Quantities

A quantity is a number $x$ and a unit $U$. It stores $x$ exactly as you gave it, and the unit is part of the type. A
quantity is therefore as large as the number inside it.

## Make one

```cpp
auto a = kilometers(5);              // stores a double, kilometers(5.0f) stores a float
quantity<units::kilometer_t> b{5.0}; // the same type, written out
```

## Convert

```cpp
auto c = meters(a);                  // 5000 m
quantity<units::meter_t> d = a;      // 5000 m
```

For a unit with the size $s_U$ in SI units, the number changes as $x_V = x_U\, s_U / s_V$. Masses are special. The product
$GM$ of the Sun or a planet is known much better than $G$, so each mass unit stores its $GM$. The ratio of two masses never
goes through $G$ and stays exact.

An implicit conversion never loses range or precision. A `double` does not silently become a `float`.

## Calculate

| Expression | Result |
|---|---|
| `a + b`, `a - b` | In the unit of `a` |
| `2 * a`, `a / 2` | In the unit of `a` |
| `a * b`, `a / b` | In the product or quotient of the units |
| `a / b` with equal dimensions | A ratio. It turns into a plain number by itself |

```cpp
auto sum = kilometers(1) + meters(500);                          // 1.5 km
auto speed = kilometers_per_second(kilometers(10) / seconds(2)); // 5 km/s
```

## Compare

```cpp
bool less = kilometers(1) < au(1);
bool close = approximately_equal(kilometers(1), meters(1001), meters(2));
```

`<` and `==` have no hidden tolerance. For results with rounding errors, use `approximately_equal(a, b, tolerance)`. It
checks $|a-b| \le \epsilon$, and the tolerance has a unit too.

## Functions

| Call | Result |
|---|---|
| `squared(x)`, `cubed(x)`, `inverse(x)` | $x^2$, $x^3$, $1/x$ |
| `sqrt(x)`, `cbrt(x)`, `root<N>(x)` | Roots of the number and the unit |
| `pow<P, Q>(x)` | $x^{P/Q}$ |
| `hypot(x, y)`, `hypot(x, y, z)` | $\sqrt{x^2+y^2+z^2}$ in the first unit, without overflow on the way |
| `abs`, `min`, `max`, `clamp` | As in the standard library, in the first unit |

The exponents of `pow` and `root` are template arguments, because the unit of the result depends on them.

## Lists

A unit also converts a whole list. This is lazy: nothing is calculated until you read a value. `collect()` stores the
result.

```cpp
std::vector samples{1.0, 2.0};
auto distances = collect(parsecs(samples));     // 1 pc, 2 pc
```

Keep `samples` alive as long as you use the lazy version.

## Durations of the standard library

```cpp
auto delay = from_chrono(std::chrono::minutes{2}); // 120 s
auto timeout = to_chrono(hours(1.5));              // 5400 s
```
