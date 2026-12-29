# Vectors and angles

## Vectors

Two numbers make a `vec2` and three make a `vec3`. Each component is a quantity:

```cpp
auto r = au(1, 0, 0);
auto v = kilometers_per_second(0, 30, 0);
auto h = cross(r, v);                    // angular momentum per unit of mass
```

| Call | Formula |
|---|---|
| `dot(a, b)` | $\sum_i a_i b_i$ |
| `cross(a, b)` | $\mathbf a \times \mathbf b$. In 2D it is the number $a_x b_y - a_y b_x$ |
| `magnitude(v)`, `squared_magnitude(v)` | $\lvert\mathbf v\rvert$ and $\lvert\mathbf v\rvert^2$ |
| `distance(a, b)` | $\lvert\mathbf a - \mathbf b\rvert$ in the unit of `a` |
| `normalize(v)` | $\mathbf v / \lvert\mathbf v\rvert$, a vector of plain numbers |
| `project(a, b)` | The part of $\mathbf a$ along $\mathbf b$ |
| `rotate(v, angle)` | Turn a 2D vector counterclockwise |
| `rotate(v, axis, angle)` | Turn a 3D vector around an axis, with the formula of Rodrigues |

```cpp
auto turned = rotate(r, vec3{0., 0., 1.}, degrees(90));
```

## Angles

An angle has its own type, so you cannot pass degrees to a function that expects radians:

```cpp
double sine = sin(degrees(90));                 // 1
auto wrapped = wrap_positive(degrees(-90));     // 270 deg
```

- `sin`, `cos` and `tan` take an angle. `asin`, `acos`, `atan` and `atan2` return one.
- `wrap_positive` moves an angle to one full turn from zero, and `wrap_signed` to half a turn on both sides of zero.
- `angle.radians()` gives the plain number for your own formulas.

An angle over a time is an angular rate:

```cpp
auto rate = degrees(90) / days(2);              // 45 deg/day
```
