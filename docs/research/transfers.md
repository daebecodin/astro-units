# Transfers between planets

**How much speed and time does a flight to another planet need?**

The classic answer is the Hohmann transfer: half an ellipse that touches both orbits. The engine burns twice, once to leave
and once to arrive. With $\mu = GM_\odot$ and the radii $r_1$ and $r_2$:

$$
\Delta v_1 = \sqrt{\frac{\mu}{r_1}}\left(\sqrt{\frac{2r_2}{r_1+r_2}}-1\right),
\qquad
\Delta v_2 = \sqrt{\frac{\mu}{r_2}}\left(1-\sqrt{\frac{2r_1}{r_1+r_2}}\right)
$$

$$
t = \pi\sqrt{\frac{(r_1+r_2)^3}{8\mu}}
$$

[Hohmann transfers from the orbit of the Earth](../plots/transfer.html){ .plot .tall }

## Result

| Target | Speed change | Travel time |
|---|---|---|
| Venus | 5.21 km/s | 0.40 yr |
| Mars | 5.60 km/s | 0.71 yr |
| Jupiter | 14.44 km/s | 2.73 yr |
| Saturn | 15.73 km/s | 6.05 yr |

The speed change grows quickly at first and then hardly at all. Saturn costs only 1.3 km/s more than Jupiter. What grows is
the time.

## Limits of this model

The orbits are circles in one plane, and only the Sun pulls. A real mission also has to climb out of the gravity of the
Earth, and it can use the gravity of the target planet to save fuel.

## The units at work

The functions accept any unit of length and return the speed in km/s. Passing a time by mistake does not compile:

```cpp
auto speed_change(length_quantity auto from, length_quantity auto to);

speed_change(au(1), kilometers(227.9e6));   // fine, the units may differ
speed_change(au(1), years(1));              // ERROR: a time is not a length
```

??? example "The program"

    ```cpp title="docs/examples/transfer.cpp"
    --8<-- "docs/examples/transfer.cpp"
    ```
