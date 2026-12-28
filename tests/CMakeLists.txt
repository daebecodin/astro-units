find_package(GTest REQUIRED)
include(GoogleTest)
add_executable(units_tests
    test_numerical.cpp
    test_throw_if.cpp
    units/test_units.cpp
    units/quantity/test_quantity_vector.cpp
    units/quantity/test_format.cpp
    units/quantity/test_quantity_range.cpp
)
target_link_libraries(units_tests PRIVATE astro_units GTest::gtest_main)
gtest_discover_tests(units_tests)
