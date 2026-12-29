# Units and constants

## Units

| Dimension | Functions |
|---|---|
| Length | `meters`, `kilometers`, `au`, `light_years`, `parsecs`, `kiloparsecs`, `megaparsecs` |
| Mass | `kilograms`, `earth_masses`, `jupiter_masses`, `solar_masses` |
| Time | `seconds`, `minutes`, `hours`, `days`, `years`, `megayears`, `gigayears` |
| Velocity | `meters_per_second`, `kilometers_per_second`, `au_per_year` |
| Acceleration | `meters_per_second_squared`, `kilometers_per_second_squared` |
| Gravitational parameter | `meters_cubed_per_second_squared`, `kilometers_cubed_per_second_squared`, `au_cubed_per_year_squared` |
| Energy | `joules`, `joules_per_kilogram` |
| Density and pressure | `kilograms_per_cubic_meter`, `pascals` |
| Angle | `radians`, `degrees`, `arcminutes`, `arcseconds` |
| Angular rate | `radians_per_second`, `degrees_per_second`, `radians_per_day`, `degrees_per_day` |

A year is a Julian year of 365.25 days. Multiply and divide quantities to get any other unit.

## Constants

These are quantities in `astro::constants`.

| Name | Meaning | Value |
|---|---|---|
| `G` | Gravitational constant | 6.67430e-11 m³/(kg·s²) |
| `c` | Speed of light | 299792458 m/s |
| `au` | Astronomical unit | 149597870700 m |
| `parsec`, `light_year` | Lengths in meters | 648000/π AU, `c` × 1 year |
| `julian_year` | Year in seconds | 31557600 s |
| `solar_gm` | GM of the Sun | 1.3271244e20 m³/s² |
| `earth_gm` | GM of the Earth | 3.986004e14 m³/s² |
| `jupiter_gm` | GM of Jupiter | 1.2668653e17 m³/s² |
| `solar_mass`, `earth_mass`, `jupiter_mass` | One mass unit | GM / `G` |

The mass units hold a nominal $GM$ and not a measured mass in kilograms. The presets of astro use separate, measured values.
