#include "astro_units.h"

#include <array>
#include <concepts>
#include <gtest/gtest.h>
#include <list>
#include <memory>
#include <ranges>
#include <string>
#include <vector>

namespace
{
using namespace astro;

template <typename Real> class QuantityRange : public ::testing::Test
{
};
using Scalars = ::testing::Types<float, double>;
TYPED_TEST_SUITE(QuantityRange, Scalars);

/** `One` is the expected type of a single value. A list must convert each element the same way. */
template <typename One, typename Real> void check_unit(auto unit)
{
    static_assert(std::same_as<decltype(unit(Real{1})), One>);
    const std::vector<Real> numbers{Real{0}, Real{1}, Real{-2.5}, Real{365.25}};
    const auto converted = unit(numbers);
    static_assert(std::same_as<std::ranges::range_value_t<decltype(converted)>, One>);
    ASSERT_EQ(converted.size(), numbers.size());
    for (std::size_t i = 0; i < numbers.size(); ++i)
    {
        EXPECT_EQ(converted[i].value(), numbers[i]);
    }
    /* A list that already has the unit keeps its values. */
    EXPECT_EQ(collect(value(unit(converted))), numbers);
}

TYPED_TEST(QuantityRange, EveryUnitConvertsLists)
{
    using R = TypeParam;
    check_unit<quantity<units::second_t, R>, R>(seconds);
    check_unit<quantity<units::minute_t, R>, R>(minutes);
    check_unit<quantity<units::hour_t, R>, R>(hours);
    check_unit<quantity<units::day_t, R>, R>(days);
    check_unit<quantity<units::year_t, R>, R>(years);
    check_unit<quantity<units::megayear_t, R>, R>(megayears);
    check_unit<quantity<units::gigayear_t, R>, R>(gigayears);
    check_unit<quantity<units::kilogram_t, R>, R>(kilograms);
    check_unit<quantity<units::earth_mass_t, R>, R>(earth_masses);
    check_unit<quantity<units::jupiter_mass_t, R>, R>(jupiter_masses);
    check_unit<quantity<units::solar_mass_t, R>, R>(solar_masses);

    check_unit<quantity<units::meter_t, R>, R>(meters);
    check_unit<quantity<units::kilometer_t, R>, R>(kilometers);
    check_unit<quantity<units::au_t, R>, R>(au);
    check_unit<quantity<units::parsec_t, R>, R>(parsecs);
    check_unit<quantity<units::kiloparsec_t, R>, R>(kiloparsecs);
    check_unit<quantity<units::megaparsec_t, R>, R>(megaparsecs);
    check_unit<quantity<units::light_year_t, R>, R>(light_years);
    check_unit<quantity<units::meter_per_second, R>, R>(meters_per_second);
    check_unit<quantity<units::kilometer_per_second, R>, R>(kilometers_per_second);
    check_unit<quantity<units::au_per_year, R>, R>(au_per_year);
    check_unit<quantity<units::meter_per_second_squared, R>, R>(meters_per_second_squared);
    check_unit<quantity<units::kilometer_per_second_squared, R>, R>(kilometers_per_second_squared);

    check_unit<quantity<units::meter_cubed_per_second_squared, R>, R>(meters_cubed_per_second_squared);
    check_unit<quantity<units::kilometer_cubed_per_second_squared, R>, R>(kilometers_cubed_per_second_squared);
    check_unit<quantity<units::au_cubed_per_year_squared, R>, R>(au_cubed_per_year_squared);
    check_unit<quantity<units::joule_per_kilogram, R>, R>(joules_per_kilogram);
    check_unit<quantity<units::joule, R>, R>(joules);
    check_unit<quantity<units::kilogram_per_cubic_meter, R>, R>(kilograms_per_cubic_meter);
    check_unit<quantity<units::pascal, R>, R>(pascals);

    check_unit<angle<angle_unit::radian, R>, R>(radians);
    check_unit<angle<angle_unit::degree, R>, R>(degrees);
    check_unit<angle<angle_unit::arcminute, R>, R>(arcminutes);
    check_unit<angle<angle_unit::arcsecond, R>, R>(arcseconds);
    check_unit<angular_rate<angle_unit::radian, units::second_t, R>, R>(radians_per_second);
    check_unit<angular_rate<angle_unit::degree, units::second_t, R>, R>(degrees_per_second);
    check_unit<angular_rate<angle_unit::radian, units::day_t, R>, R>(radians_per_day);
    check_unit<angular_rate<angle_unit::degree, units::day_t, R>, R>(degrees_per_day);
}

TEST(QuantityRangeViews, ConvertsBetweenUnits)
{
    const std::vector times{hours(1.), hours(2.5)};
    EXPECT_EQ(collect(value(minutes(times))), (std::vector{60., 150.}));
    EXPECT_EQ(collect(si(times)), (std::vector{3600., 9000.}));
    const std::vector angles{degrees(1.), degrees(-2.)};
    EXPECT_EQ(collect(value(arcminutes(angles))), (std::vector{60., -120.}));
    const std::array rates{degrees_per_second(1.)};
    EXPECT_EQ(collect(value(degrees_per_day(rates))), (std::vector{86400.}));
}

TEST(QuantityRangeViews, ConvertsVectors)
{
    const std::vector<vec3<double>> points{{1, 2, 3}, {4, 5, 6}};
    const auto positions = kilometers(points);
    EXPECT_EQ(collect(value(positions)), points);
    EXPECT_EQ(collect(value(meters(positions))).back(), (vec3{4000., 5000., 6000.}));
    EXPECT_EQ(collect(si(positions)).front(), (vec3{1000., 2000., 3000.}));
}

/** Each unit is an object, so an algorithm can call it directly. */
TEST(QuantityRangeViews, UnitsArePassedToAlgorithms)
{
    const std::vector numbers{1., 2.};
    EXPECT_EQ(collect(value(numbers | std::views::transform(days))), numbers);
    std::vector<quantity<units::au_t, double>> lengths(numbers.size());
    std::ranges::transform(numbers, lengths.begin(), au);
    EXPECT_EQ(lengths.back().value(), 2);
    static_assert(days(48.) == hours(1152.) && au(1., 0.).x.value() == 1);
}

/** A list is rejected for the same reasons as one of its elements. */
template <class Unit, class... Input> constexpr bool accepts = std::invocable<const Unit &, Input...>;
using length = decltype(meters(1));
using elapsed = decltype(seconds(1));
static_assert(accepts<decltype(days), double> && accepts<decltype(days), std::vector<double>>);
static_assert(accepts<decltype(days), elapsed> && accepts<decltype(days), std::vector<elapsed>>);
static_assert(!accepts<decltype(days), length> && !accepts<decltype(days), std::vector<length>>);
static_assert(!accepts<decltype(degrees), elapsed> && !accepts<decltype(degrees), std::vector<elapsed>>);
static_assert(!accepts<decltype(degrees_per_day), decltype(degrees(1))>);
static_assert(!accepts<decltype(days), std::vector<std::string>>);
static_assert(!accepts<decltype(days), double, double> && accepts<decltype(au), double, double>);

/** Integers become double, as they do for a single value. */
TEST(QuantityRangeViews, ConvertsIntegersToDouble)
{
    const auto lengths = au(std::list<int>{1, 2});
    static_assert(std::same_as<std::ranges::range_value_t<decltype(lengths)>, quantity<units::au_t, double>>);
    EXPECT_EQ(collect(value(degrees(std::array{1, 2}))), (std::vector{1., 2.}));
}

TEST(QuantityRangeViews, BorrowsNamedListsAndOwnsTemporaries)
{
    std::vector numbers{1., 2.};
    const auto borrowed = days(numbers);
    numbers[0] = 7;
    EXPECT_EQ(borrowed.front().value(), 7) << "A named list is read when the element is used";

    const auto owned = days(std::vector{3., 4.});
    EXPECT_EQ(owned.back().value(), 4);
    EXPECT_TRUE(days(std::vector<double>{}).empty());
}

TEST(QuantityRangeViews, AcceptsPipelinesAndMoveOnlyViews)
{
    const std::vector numbers{1., 2., 3.};
    const auto doubled = numbers | std::views::transform([](double x) { return 2 * x; });
    EXPECT_EQ(collect(value(meters(doubled | std::views::drop(1)))), (std::vector{4., 6.}));

    /* The captured pointer makes the view move-only, so a named one can only be borrowed. */
    auto factor = [scale = std::make_unique<double>(10)](double x) { return *scale * x; };
    auto scaled = numbers | std::views::transform(std::move(factor));
    static_assert(!std::copyable<decltype(scaled)>);
    EXPECT_EQ(meters(scaled).back().value(), 30);
}
} // namespace
