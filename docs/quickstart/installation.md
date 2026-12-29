# Installation

You need a C++23 compiler. Without a build system, add `include/` to your include path.

**CMake.** Add the repository as a subdirectory:

```cmake
add_subdirectory(astro-units)
target_link_libraries(my_app PRIVATE astro_units)
```

**Conan 2.** The package is not on ConanCenter, so create it once on each machine:

```sh
conan create . --build=missing
```

Then add `astro-units/0.1.0` to your `conanfile.txt`, or call `self.requires("astro-units/0.1.0")` in your `conanfile.py`:

```ini
[requires]
astro-units/0.1.0

[generators]
CMakeDeps
CMakeToolchain
```

```cmake
find_package(astro_units CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE astro_units)
```

The Conan profile needs `compiler.cppstd=23` or newer.

## Run the tests

This needs CMake 3.23 or newer and Conan 2.

```sh
conan install . --build=missing
cmake --preset conan-release
cmake --build --preset conan-release --parallel
ctest --preset conan-release --output-on-failure
```
