# astro-units

A header-only C++23 library for physical units in astronomy. It checks dimensions at compile time and converts between SI, astronomical, galactic and your own units.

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
    const auto speed = astro::sqrt(mu / radius);
    const auto period = 2 * std::numbers::pi * astro::sqrt(astro::cubed(radius) / mu);

    std::println("{:.2f}", kilometers_per_second(speed)); // 29.78 km/s
    std::println("{:.2f}", days(period));                 // 365.26 day
}
```

`units::au` describes a unit, and `astro::au(1)` creates a quantity. Adding a length to a time does not compile.

## Build and test

A C++23 compiler is enough to use the library: add `include/` to your include path. The tests also need CMake 3.23 or newer and Conan 2.

```sh
conan install . --build=missing
cmake --preset conan-release
cmake --build --preset conan-release --parallel
ctest --preset conan-release --output-on-failure
```

## Use it in another project

Create the package in your local Conan cache. This also runs the tests.

```sh
conan create . --build=missing
```

It is not on ConanCenter, so do this once on every machine that needs it. Then require it in the other project's `conanfile.py`:

```python
def requirements(self):
    self.requires("astro-units/0.1.0")
```

or in its `conanfile.txt`:

```ini
[requires]
astro-units/0.1.0

[generators]
CMakeDeps
CMakeToolchain
```

Link the `astro_units` target in CMake. The Conan profile needs `compiler.cppstd=23` or newer.

```cmake
find_package(astro_units CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE astro_units)
```

Without Conan, add the repository as a subdirectory. The target has the same name.

```cmake
add_subdirectory(astro-units)
target_link_libraries(my_app PRIVATE astro_units)
```

## License

[MIT](LICENSE)
