#include "astro_units.h"

#include <concepts>
#include <gtest/gtest.h>
#include <limits>
#include <numbers>
#include <type_traits>

namespace
{
static_assert(std::same_as<::units::meter_t, astro::units::meter_t>);
static_assert(::units::astronomical.length.meters == ::units::au.meters);

using namespace astro;

static_assert(std::same_as<dimensions::dimension<>, dimensions::dimensionless>);
static_assert(std::same_as<dimensions::length::length, std::ratio<1>>);
static_assert(std::same_as<dimensions::mass::mass, std::ratio<1>>);
static_assert(std::same_as<dimensions::time::time, std::ratio<1>>);
static_assert(!std::same_as<dimensions::length, dimensions::time>);

using fractional = dimensions::dimension<std::ratio<3, 2>, std::ratio<0>, std::ratio<-1>>;
static_assert(std::same_as<fractional, dimensions::dimension<std::ratio<6, 4>, std::ratio<0, 3>, std::ratio<2, -2>>>);
static_assert(std::same_as<fractional::time, std::ratio<-1>>);

using half_length = dimensions::dimension<std::ratio<1, 2>>;
static_assert(std::same_as<dimensions::multiply<half_length, half_length>, dimensions::length>);
static_assert(
    std::same_as<dimensions::multiply<dimensions::mass, dimensions::dim<1, 0, -2>>, dimensions::dim<1, 1, -2>>);
static_assert(
    std::same_as<dimensions::multiply<dimensions::dim<3, -1, -2>, dimensions::mass>, dimensions::dim<3, 0, -2>>);
static_assert(std::same_as<dimensions::multiply<dimensions::dim<1, 0, -1>, dimensions::time>, dimensions::length>);

namespace d = dimensions;

struct length_tag
{
    using dimension_type = d::length;
};
struct invalid_tag
{
    using dimension_type = double;
};

template <typename T>
concept valid_exponent = requires { typename d::dimension<T>; };

template <typename T>
concept can_multiply_length = requires { typename d::multiply<T, d::length>; };

static_assert(valid_exponent<std::ratio<-1, 2>>);
static_assert(!valid_exponent<std::true_type>);
static_assert(d::dimension_type<const fractional &>);
static_assert(d::has_dimension<length_tag> && !d::dimension_type<length_tag>);
static_assert(std::same_as<d::dimension_of_t<const length_tag &>, d::length>);
static_assert(d::same_dimension<length_tag, d::length>);
static_assert(!d::same_dimension<length_tag, d::time>);
static_assert(!d::has_dimension<invalid_tag> && !d::has_dimension<double>);
static_assert(!d::same_dimension<double, double>);
static_assert(d::dimensioned<d::velocity> && !d::dimensioned<d::dimensionless>);
static_assert(d::is_dimensionless<d::divide<d::velocity, d::velocity>>);
static_assert(!d::is_dimensionless<double> && !d::dimensioned<double>);
static_assert(!can_multiply_length<length_tag> && !can_multiply_length<int>);
static_assert(std::same_as<d::multiply<const d::length &, d::length>, d::area>);

template <int N>
concept valid_root = requires { typename d::root<d::length, N>; };

static_assert(!valid_root<0>);
static_assert(std::same_as<d::divide<d::length, d::length>, d::dimensionless>);
static_assert(std::same_as<d::power<d::velocity, 0>, d::dimensionless>);
static_assert(std::same_as<d::inverse<d::time>, d::dim<0, 0, -1>>);
static_assert(std::same_as<d::root<d::length, 2>, half_length>);
static_assert(std::same_as<d::power<d::length, 3, 2>, d::root<d::volume, 2>>);
static_assert(std::same_as<d::root<d::volume, 3>, d::length>);
static_assert(std::same_as<d::multiply<d::length, d::frequency>, d::velocity>);
static_assert(std::same_as<d::acceleration, d::dim<1, 0, -2>>);
static_assert(std::same_as<d::force, d::dim<1, 1, -2>>);
static_assert(std::same_as<d::momentum, d::dim<1, 1, -1>>);
static_assert(std::same_as<d::angular_momentum, d::dim<2, 1, -1>>);
static_assert(std::same_as<d::energy, d::dim<2, 1, -2>>);
static_assert(std::same_as<d::density, d::dim<-3, 1, 0>>);
static_assert(std::same_as<d::pressure, d::dim<-1, 1, -2>>);
static_assert(std::same_as<d::specific_energy, d::squared<d::velocity>>);
static_assert(std::same_as<d::specific_angular_momentum, d::dim<2, 0, -1>>);
static_assert(std::same_as<d::gravitational_constant, d::dim<3, -1, -2>>);
static_assert(std::same_as<d::gravitational_parameter, d::dim<3, 0, -2>>);

// Circular speed and orbital period, including fractional intermediate dimensions.
using mu_dimension = d::gravitational_parameter;
static_assert(std::same_as<d::root<d::divide<mu_dimension, d::length>, 2>, d::velocity>);
static_assert(std::same_as<d::root<d::divide<d::volume, mu_dimension>, 2>, d::time>);
static_assert(std::same_as<d::divide<d::power<d::length, 3, 2>, d::root<mu_dimension, 2>>, d::time>);

using meter_unit = units::unit<units::meter>;
using kilometer_unit = units::unit<units::kilometer>;
using second_unit = units::unit<units::second>;

template <typename From, typename To>
concept convertible_units = requires { units::conversion_factor<From, To>(); };

template <const auto &Descriptor>
concept valid_unit = requires { typename units::unit<Descriptor>; };

constexpr units::length invalid_length{0, "invalid"};
static_assert(!valid_unit<invalid_length>);
static_assert(units::unit_descriptor<units::length> && units::unit_type<meter_unit>);
static_assert(!units::unit_type<units::length> && !units::unit_type<d::length>);
static_assert(!std::same_as<meter_unit, kilometer_unit>);
static_assert(d::same_dimension<meter_unit, kilometer_unit>);
static_assert(!convertible_units<meter_unit, second_unit>);
static_assert(kilometer_unit::symbol == "km" && kilometer_unit::scale == 1000);
static_assert(units::conversion_factor<kilometer_unit, meter_unit>() == 1000);
static_assert(units::conversion_factor<meter_unit, kilometer_unit>() == 0.001L);
static_assert(units::conversion_factor(units::year, units::second) == 31'557'600);
static_assert(units::unit<units::kilogram>::scale == 1);
static_assert(units::conversion_factor<units::unit<units::earth_mass>, units::unit<units::solar_mass>>() ==
              (constants::earth_gm / constants::solar_gm).value());

using mixed_area = units::product_unit<kilometer_unit, meter_unit>;
using speed = units::quotient_unit<kilometer_unit, units::unit<units::hour>>;
using si_speed = units::quotient_unit<meter_unit, second_unit>;
using length_ratio = units::quotient_unit<kilometer_unit, meter_unit>;
static_assert(d::same_dimension<mixed_area, d::area> && mixed_area::scale == 1000);
static_assert(90 * units::conversion_factor<speed, si_speed>() == 25);
static_assert(d::is_dimensionless<length_ratio> && length_ratio::scale == 1000);
static_assert(units::inverse<kilometer_unit>::scale == 0.001L);
static_assert(units::power<kilometer_unit, 0>::scale == 1);
static_assert(units::root<units::cubed<kilometer_unit>, 3>::scale == 1000);

using km_mu = units::quotient_unit<units::cubed<kilometer_unit>, units::squared<second_unit>>;
using circular_speed = units::root<units::quotient_unit<km_mu, kilometer_unit>, 2>;
static_assert(d::same_dimension<km_mu, d::gravitational_parameter>);
static_assert(units::conversion_factor<circular_speed, si_speed>() == 1000);

template <typename Source, typename Target>
concept quantity_converts_to = requires(Source q) { q.template convert<Target>(); };

using distance = quantity<kilometer_unit>;
static_assert(sizeof(distance) == sizeof(double) && distance{}.value() == 0);
static_assert(!std::is_convertible_v<double, distance>);
static_assert(!quantity_converts_to<distance, second_unit>);
static_assert(std::same_as<decltype(quantity<speed, float>{}.convert<si_speed>()), quantity<si_speed, float>>);
static_assert(quantity<speed>{-90}.value() == -90 && quantity<speed>{-90}.si() == -25);
static_assert(quantity<speed>{-90}.convert<si_speed>().value() == -25);
static_assert(quantity<kilometer_unit, long double>{1.5L}.convert<meter_unit>().value() == 1500);
static_assert(quantity<length_ratio>{0.002}.value() == 2);

template <typename Source, const auto &Target>
concept converts_to_descriptor = requires(Source q) { q.template convert<Target>(); };

using float_km = quantity<kilometer_unit, float>;
using double_m = quantity<meter_unit>;
constexpr double_m widened = float_km{-1.5f};
static_assert(widened.value() == -1500);
static_assert(std::is_convertible_v<distance, double_m>);
static_assert(!std::is_convertible_v<double_m, float_km>);
static_assert(!std::is_convertible_v<distance, quantity<second_unit>>);
static_assert(!converts_to_descriptor<distance, units::second>);
static_assert(!converts_to_descriptor<distance, invalid_length>);
static_assert(widened.convert<units::kilometer, float>().value() == -1.5f);
static_assert(float_km{1e36f}.convert<meter_unit, double>().value() > std::numeric_limits<float>::max());

constexpr auto parsecs = distance{1}.convert<units::parsec, long double>();
static_assert(std::same_as<decltype(parsecs.value()), long double>);
static_assert(parsecs.value() == 1000.0L / (149'597'870'700.0L * (648'000.0L / std::numbers::pi_v<long double>)));
static_assert(units::unit<units::earth_mass>::scale == 3.986004e14L / 6.67430e-11L);

template <typename A, typename B>
concept can_add = requires(A a, B b) { a + b; };

template <typename A, typename B>
concept can_compare = requires(A a, B b) { a <=> b; };

using seconds_quantity = quantity<second_unit>;
static_assert(!can_add<distance, seconds_quantity> && !can_compare<distance, seconds_quantity>);
static_assert(std::same_as<decltype(float_km{1} + double_m{500}), distance>);
static_assert((float_km{1} + double_m{500}).value() == 1.5);
static_assert((double_m{500} - distance{1}).value() == -500);
static_assert((distance{2} * double_m{3}).si() == 6000);
static_assert((distance{1} / seconds_quantity{2}).si() == 500);
static_assert((1 / seconds_quantity{4}).value() == 0.25);
constexpr auto ratio = distance{1} / double_m{500};
static_assert((ratio + ratio).value() == 4 && (ratio * double_m{3}).si() == 6);

constexpr auto fraction = distance{3} / double_m{2000};
constexpr double normalized_fraction = fraction;
static_assert(normalized_fraction == 1.5 && fraction.convert<units::unity>().value() == 1.5);
static_assert(std::is_convertible_v<dimensionless<float>, double>);
static_assert(!std::is_convertible_v<decltype(fraction), int>);
static_assert(!std::is_convertible_v<decltype(fraction), bool>);
static_assert(!std::is_convertible_v<decltype(fraction), float>);
static_assert(!std::is_convertible_v<double_m, double> && !can_add<double_m, double>);
static_assert(std::same_as<decltype(fraction + 1), double>);
static_assert(fraction + 1 == 2.5 && 1 + fraction == 2.5);
static_assert(fraction - 1 == 0.5 && 1 - fraction == -0.5);
static_assert(1 < fraction && fraction < 2 && 1.5 == fraction);
static_assert(std::same_as<decltype(fraction * double_m{4}), double_m>);
static_assert((fraction * double_m{4}).value() == 6 && (double_m{6} / fraction).value() == 4);
static_assert((fraction / seconds_quantity{3}).value() == 0.5);
static_assert((fraction / fraction).value() == 1);

template <typename A, typename B>
concept can_clamp = requires(A a, B b) { astro::clamp(a, a, b); };
static_assert(!can_clamp<distance, seconds_quantity>);
static_assert(std::same_as<decltype(astro::clamp(float_km{1}, double_m{0}, distance{2})), distance>);
static_assert(astro::clamp(distance{1}, double_m{500}, double_m{1500}).value() == 1);
static_assert(astro::min(distance{1}, double_m{500}).value() == 0.5);
static_assert(astro::max(double_m{500}, distance{1}).value() == 1000);
static_assert(astro::abs(-fraction).value() == 1.5);
static_assert(astro::squared(fraction).value() == 2.25);
static_assert(astro::inverse(seconds_quantity{4}).value() == 0.25);
static_assert(astro::pow<0>(distance{0}).value() == 1);
static_assert(astro::pow<2, 3>(distance{-8}).value() == 4);
static_assert(astro::root<3>(distance{-8}).value() == -2);
static_assert(astro::hypot(float_km{3}, double_m{4000}).value() == 5);
static_assert(astro::hypot(distance{0}, double_m{0}, distance{0}).value() == 0);

TEST(UnitsTest, NamedQuantityConversions)
{
    static_assert(minutes(seconds(90)).value() == 1.5);
    static_assert(std::same_as<decltype(hours(minutes(1.f))), quantity<units::hour_t, float>>);
    static_assert(kilometers_cubed_per_second_squared(meters_cubed_per_second_squared(1'000'000'000)).value() == 1);
    EXPECT_EQ(earth_masses(solar_masses(1)), solar_masses(1).convert<units::earth_mass_t>());
    EXPECT_EQ(joules(kilograms(2) * joules_per_kilogram(-3)).value(), -6);
}

TEST(UnitsTest, ClampMixedBounds)
{
    EXPECT_EQ(astro::clamp(distance{0}, double_m{500}, distance{1}).value(), 0.5);
    EXPECT_EQ(astro::clamp(distance{2}, double_m{500}, distance{1}).value(), 1);
    EXPECT_EQ(astro::clamp(distance{2}, distance{1}, double_m{1000}).value(), 1);
    EXPECT_THROW((void)astro::clamp(distance{2}, distance{1}, double_m{999}), std::invalid_argument);
    const auto nan = std::numeric_limits<double>::quiet_NaN();
    EXPECT_THROW((void)astro::clamp(distance{2}, double_m{nan}, distance{3}), std::invalid_argument);
}

TEST(UnitsTest, QuantityPowerDomainAndNorm)
{
    EXPECT_THROW((void)astro::sqrt(distance{-1}), std::domain_error);
    EXPECT_THROW((void)astro::inverse(seconds_quantity{0}), std::domain_error);
    EXPECT_THROW((void)astro::squared(distance{std::numeric_limits<double>::infinity()}), std::domain_error);
    EXPECT_DOUBLE_EQ(astro::cbrt(distance{-8}).value(), -2);
    EXPECT_DOUBLE_EQ((astro::pow<2, 3>(distance{-8}).value()), 4);
    EXPECT_DOUBLE_EQ(astro::hypot(distance{2}, double_m{3000}, distance{6}).value(), 7);
    EXPECT_DOUBLE_EQ(astro::hypot(fraction, ratio).value(), 2.5);
    EXPECT_DOUBLE_EQ(astro::hypot(double_m{3e200}, double_m{4e200}).value(), 5e200);
}

static_assert(std::same_as<decltype(kilometers(1)), distance>);
static_assert(std::same_as<decltype(kilometers(1.0f)), float_km>);
static_assert(std::same_as<decltype(meters(1.0L)), quantity<meter_unit, long double>>);
static_assert((kilometers(1) / 2).value() == 0.5);
static_assert(kilometers_per_second(3).si() == 3000);
static_assert(kilometers_cubed_per_second_squared(1).si() == 1e9L);
static_assert(light_years(1).si() == 9'460'730'472'580'800.0);
static_assert(units::kilometer_per_second::symbol == "km/s");
static_assert(std::is_convertible_v<decltype(au(1)), length_input>);
static_assert(!std::is_convertible_v<decltype(au(1)), mass_input>);
constexpr auto wide_value = 1.0L + std::numeric_limits<long double>::epsilon();
static_assert(length_input{meters(wide_value)}.resolve<long double>(units::si) == wide_value);
static_assert(resolve<long double>(solar_masses(wide_value), units::astronomical) == wide_value);

template <typename A, typename B>
concept can_multiply = requires(A a, B b) { a * b; };

static_assert(!can_multiply<decltype(degrees(1)), decltype(radians(1))>);
static_assert(!can_add<decltype(degrees(1)), distance>);
static_assert(!std::is_convertible_v<distance, time_input>);
static_assert(!std::is_convertible_v<dimensionless<>, angle_input<double>>);
static_assert(std::same_as<decltype(degrees(1.0f)), angle<angle_unit::degree, float>>);
static_assert(degrees(1080).value() == 1080);
static_assert(degrees(90) == radians(std::numbers::pi / 2));
static_assert((degrees(1) + arcminutes(30)).value() == 1.5);
static_assert((degrees(90) / degrees(180)).value() == 0.5);
static_assert((2 * degrees(45) - degrees(30)) / 2 == degrees(30));
static_assert(arcseconds(3600) == degrees(1));
static_assert((years(1) / hours(6)).value() == 1461);
static_assert((kilometers(100) / seconds(5)) == kilometers_per_second(20));
static_assert((minutes(1) / 2).si() == 30);
static_assert(megayears(1) == years(1'000'000) && gigayears(1) == megayears(1000));
static_assert(to_chrono(hours(1.5)).count() == 5400);
static_assert(from_chrono(std::chrono::milliseconds{125}).value() == 0.125);
static_assert(resolve<long double>(seconds(wide_value), units::si) == wide_value);

TEST(UnitsTest, AngleArithmetic)
{
    EXPECT_DOUBLE_EQ((degrees(90) + radians(std::numbers::pi / 2)).value(), 180);
    EXPECT_EQ(degrees(90).convert<angle_unit::arcsecond>().value(), 324000);
    EXPECT_THROW((void)(degrees(1) / 0), std::domain_error);
    EXPECT_THROW((void)(degrees(1) / radians(0)), std::domain_error);
}

TEST(UnitsTest, AngleMath)
{
    EXPECT_DOUBLE_EQ(astro::sin(degrees(30)), 0.5);
    EXPECT_DOUBLE_EQ(astro::cos(degrees(60)), 0.5);
    EXPECT_DOUBLE_EQ(astro::tan(degrees(45)), 1);
    EXPECT_DOUBLE_EQ(astro::asin(0.5).value(), std::numbers::pi / 6);
    EXPECT_DOUBLE_EQ(astro::acos(0.5).value(), std::numbers::pi / 3);
    EXPECT_DOUBLE_EQ(astro::atan(1).value(), std::numbers::pi / 4);
    EXPECT_DOUBLE_EQ(astro::atan2(kilometers(3), meters(4000)).value(), std::atan2(3, 4));
    EXPECT_EQ(wrap_positive(degrees(-45)), degrees(315));
    EXPECT_EQ(wrap_positive(arcminutes(21600)), arcminutes(0));
    EXPECT_EQ(wrap_signed(degrees(180)), degrees(-180));
    EXPECT_EQ(wrap_signed(degrees(-180)), degrees(-180));
    EXPECT_EQ(wrap_signed(degrees(370)), degrees(10));
}

TEST(UnitsTest, SphQuantities)
{
    constexpr auto density = kilograms_per_cubic_meter(1000);
    constexpr auto energy = joules_per_kilogram(2);
    constexpr double gamma = 1.4;
    constexpr auto pressure = (gamma - 1) * density * energy;
    static_assert(d::same_dimension<decltype(pressure), d::pressure>);
    EXPECT_TRUE(approximately_equal(pressure, pascals(800), pascals(1e-10)));
    EXPECT_EQ(kilograms(3) * energy, joules(6));
}

static_assert(quantity_of<decltype(constants::G), d::gravitational_constant>);
static_assert(quantity_of<decltype(constants::c), d::velocity>);
static_assert(gm_quantity<decltype(constants::G * kilograms(1))>);
static_assert(mass_quantity<decltype(constants::solar_mass)>);
static_assert(!gravity_source<distance> && !gravity_source<units::kilogram_t>);
static_assert(!gravity_source<double> && !gravity_source<seconds_quantity>);
static_assert(constants::light_year == constants::c * constants::julian_year);
static_assert(constants::julian_year == days(365.25));
static_assert(constants::parsec == astro::parsecs(1));

TEST(UnitsTest, MassToGravitationalParameter)
{
    static_assert(gravitational_parameter(constants::solar_mass) == constants::solar_gm);
    static_assert(gravitational_parameter(constants::earth_mass) == constants::earth_gm);
    static_assert(gravitational_parameter(constants::jupiter_mass) == constants::jupiter_gm);
    constexpr auto derived_mass = joules(20) / joules_per_kilogram(2);
    static_assert(gravitational_parameter(derived_mass) == gravitational_parameter(kilograms(10)));
    EXPECT_DOUBLE_EQ(gravitational_parameter(kilograms(10)).si(), 6.67430e-10);
    EXPECT_EQ(gravitational_parameter(earth_masses(0)).value(), 0);
}

TEST(UnitsTest, CircularOrbitQuantityMath)
{
    constexpr auto radius = kilometers(7000);
    constexpr auto mu = kilometers_cubed_per_second_squared(398600.4);
    constexpr auto velocity = astro::sqrt(mu / radius);
    constexpr auto period = 2 * std::numbers::pi * astro::sqrt(astro::cubed(radius) / mu);
    static_assert(d::same_dimension<decltype(velocity), d::velocity>);
    static_assert(d::same_dimension<decltype(period), d::time>);
    EXPECT_NEAR(velocity.si(), 7546.05, 0.01);
    EXPECT_NEAR(period.si(), 5828.52, 0.01);
}

TEST(UnitsTest, DimensionlessAssignment)
{
    double_m length{10};
    length *= fraction;
    EXPECT_DOUBLE_EQ(length.value(), 15);
    length /= fraction;
    EXPECT_THROW(length /= dimensionless<>{}, std::domain_error);
    EXPECT_DOUBLE_EQ(length.value(), 10);
}

constexpr auto potential = quantity<km_mu>{100} / distance{2};
static_assert(d::same_dimension<decltype(potential), d::specific_energy>);
constexpr auto orbital_speed = distance{10} / seconds_quantity{2};
constexpr auto specific_energy = 0.5 * orbital_speed * orbital_speed - potential;
static_assert(specific_energy.value() == -37.5 && (+potential / 2).value() == 25);

TEST(UnitsTest, QuantityComparison)
{
    constexpr distance km{1};
    static_assert(km == double_m{1000} && double_m{1000} == km);
    static_assert(km > double_m{999} && -km < double_m{-999});
    static_assert(km != double_m{1001} && approximately_equal(km, double_m{1001}, double_m{1}));
    EXPECT_THROW((void)approximately_equal(km, km, double_m{-1}), std::invalid_argument);

    constexpr auto limit = std::numeric_limits<long double>::max();
    constexpr quantity<kilometer_unit, long double> far{limit};
    constexpr quantity<meter_unit, long double> near{limit};
    static_assert(far > near && near < far && -far < -near);
    const distance nan{std::numeric_limits<double>::quiet_NaN()};
    EXPECT_FALSE(nan == double_m{1});
    EXPECT_FALSE(nan < double_m{1});
}

TEST(UnitsTest, QuantityAssignmentAndDivision)
{
    float_km x{1};
    x += double_m{500};
    x -= double_m{250};
    x *= 4;
    x /= 2.0;
    EXPECT_FLOAT_EQ(x.value(), 2.5f);
    EXPECT_THROW((void)(x / seconds_quantity{}), std::domain_error);
    EXPECT_THROW((void)(x / -0.0), std::domain_error);
    EXPECT_THROW((void)(1 / distance{}), std::domain_error);
    EXPECT_THROW(x /= 0, std::domain_error);
    EXPECT_THROW(x += distance{1e40}, std::invalid_argument);
    EXPECT_THROW(x *= 1e-60, std::invalid_argument);
    EXPECT_FLOAT_EQ(x.value(), 2.5f);
}

TEST(UnitsTest, QuantityConversionRange)
{
    const quantity<kilometer_unit, float> large{std::numeric_limits<float>::max()};
    EXPECT_THROW((void)large.si(), std::invalid_argument);
    const quantity<meter_unit> small{std::numeric_limits<double>::denorm_min()};
    EXPECT_THROW((void)small.convert<kilometer_unit>(), std::invalid_argument);
    const distance too_large{1e36};
    EXPECT_THROW((void)(too_large.convert<units::meter, float>()), std::invalid_argument);
    const double_m too_small{1e-45};
    EXPECT_THROW((void)(too_small.convert<kilometer_unit, float>()), std::invalid_argument);
}

TEST(UnitsTest, RationalUnitScales)
{
    using au_unit = units::unit<units::au>;
    EXPECT_DOUBLE_EQ((units::power<au_unit, 3, 2>::scale), constants::au.si() * std::sqrt(constants::au.si()));
    EXPECT_DOUBLE_EQ((units::power<kilometer_unit, -1, 2>::scale), 1 / std::sqrt(1000.0));
    static constexpr units::length large{1e200, "large"};
    EXPECT_DOUBLE_EQ((units::power<units::unit<large>, 3, 2>::scale), 1e300);
}

TEST(UnitsTest, RuntimeConversionFactors)
{
    const units::length foot{0.3048, "ft"};
    EXPECT_DOUBLE_EQ(units::conversion_factor(foot, units::meter), 0.3048);
    const auto raw = units::normalized();
    EXPECT_THROW((void)units::conversion_factor(raw.length, foot), std::invalid_argument);
    EXPECT_THROW((void)units::conversion_factor(raw.mass, units::kilogram), std::invalid_argument);
    const units::length large{std::numeric_limits<long double>::max(), "large"};
    const units::length small{std::numeric_limits<long double>::min(), "small"};
    EXPECT_THROW((void)units::conversion_factor(large, small), std::invalid_argument);
    EXPECT_THROW((void)units::conversion_factor(small, large), std::invalid_argument);
    for (double scale : {0.0, -1.0, std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN()})
    {
        const units::length invalid{scale, "invalid"};
        EXPECT_THROW((void)units::conversion_factor(foot, invalid), std::invalid_argument);
    }
}

constexpr auto solar = units::astronomical;
static_assert(resolve<double>(2.0, units::normalized()) == 2.0);
static_assert(resolve<double>(kilometers(2), units::si) == 2000.0);
static_assert(years(1) == days(365.25));
static_assert(hours(0.5) == minutes(30));
static_assert(units::si.convert(years(1)) == 31'557'600);
static_assert(solar.convert(days(1)) == 1.0 / 365.25);
static_assert(units::galactic.convert(years(1e6)) == 1);
static_assert(solar.convert(149'597'870'700.0, units::meter) == 1);

constexpr auto reference = units::custom(kilometers(1), constants::earth_gm, seconds(1));
static_assert(reference == units::custom(kilometers(1), earth_masses(1), seconds(1)));
static_assert(reference.has_physical_scale() && !reference.is_normalized());
static_assert(reference.convert(kilometers(3)) == 3);
static_assert(reference.convert(earth_masses(3)) == 3);
static_assert(reference.convert(constants::earth_gm) == reference.G<long double>());
static_assert(std::same_as<decltype(reference.convert<double>(meters(1.f))), double>);
static_assert(std::same_as<decltype(reference.G<float>()), float>);
static_assert(reference.factor_from<units::meter>() == 0.001L);
static_assert(reference.factor_to<units::meter>() == 1000);
static_assert(reference.factor_to<units::meter_per_second>() == 1000);
static_assert(reference.restore<units::meter>(-2.0).value() == -2000);
static_assert(reference.restore<units::kilometer_per_second>(2.0).value() == 2);
static_assert(units::normalized().convert(fraction) == 1.5);
static_assert(units::normalized().restore<length_ratio>(1.5).value() == 1.5);

TEST(UnitsTest, DimensionalScaleAndRoundTrip)
{
    constexpr auto scales = units::custom(meters(16), kilograms(2), seconds(4));
    static_assert(scales.scale<half_length>() == 4);
    static_assert(scales.scale<d::velocity>() == 4);
    static_assert(scales.scale<d::acceleration>() == 1);
    EXPECT_DOUBLE_EQ(scales.scale<d::energy>(), 32);
    const auto speed = kilometers_per_second(-3.5);
    const auto stored = scales.convert(speed);
    EXPECT_EQ(stored, -875);
    EXPECT_EQ(scales.restore<units::kilometer_per_second>(stored), speed);
    EXPECT_EQ(solar.restore<units::earth_mass>(solar.convert(earth_masses(1.0L))).value(), 1);
}

TEST(UnitsTest, NormalizedCircularOrbit)
{
    constexpr auto scales = units::normalized(au(1), constants::solar_gm);
    static_assert(scales == units::normalized(au(1), solar_masses(1)));
    static_assert(scales.has_physical_scale() && scales.is_normalized());
    constexpr auto r = scales.convert(au(1));
    constexpr auto m = scales.convert(solar_masses(1));
    EXPECT_EQ(r, 1);
    EXPECT_EQ(m, 1);
    EXPECT_NEAR(scales.G(), 1, 1e-14);
    const auto speed = std::sqrt(scales.G() * m / r);
    EXPECT_NEAR(speed, 1, 1e-14);
    const auto period = 2 * std::numbers::pi * r / speed;
    EXPECT_NEAR(scales.restore<units::day>(period).value(), 365.2569, 1e-4);
}

TEST(UnitsTest, NormalizationPairsAndTargetGravity)
{
    constexpr auto mu = meters_cubed_per_second_squared(16);
    constexpr auto from_mass = units::normalized(meters(2), mu, 2);
    constexpr auto from_time = units::normalized(meters(2), seconds(1), 2);
    constexpr auto from_both = units::normalized(mu, seconds(1), 2);
    static_assert(from_mass == from_time && from_time == from_both);
    EXPECT_DOUBLE_EQ(from_mass.G(), 2);
    EXPECT_EQ(from_time.mass.gm, 16);
    EXPECT_EQ(from_both.length.meters, 2);
    EXPECT_EQ(from_mass.time.seconds, 1);
}

TEST(UnitsTest, SphReferenceScales)
{
    constexpr auto scales = units::custom(kilometers(1000), kilograms(1e20), seconds(100));
    EXPECT_DOUBLE_EQ(scales.convert(kilograms_per_cubic_meter(1000)), 10);
    EXPECT_DOUBLE_EQ(scales.convert(pascals(1e6)), 1e-4);
    EXPECT_DOUBLE_EQ(scales.convert(joules_per_kilogram(5000)), 5e-5);
    EXPECT_DOUBLE_EQ(scales.restore<units::pascal>(1e-4).value(), 1e6);
}

TEST(UnitsTest, InvalidReferenceScales)
{
    constexpr auto pure = units::normalized(2);
    static_assert(!pure.has_physical_scale() && pure.is_normalized() && pure.G() == 2);
    EXPECT_THROW((void)pure.convert(au(1)), std::invalid_argument);
    EXPECT_THROW((void)pure.restore<units::day>(1.0), std::invalid_argument);
    EXPECT_THROW((void)units::normalized(au(0), solar_masses(1)), std::invalid_argument);
    EXPECT_THROW((void)units::normalized(au(1), solar_masses(-1)), std::invalid_argument);
    EXPECT_THROW((void)units::normalized(au(1), seconds(0)), std::invalid_argument);
    EXPECT_THROW((void)units::normalized(au(1), days(1), -1), std::invalid_argument);
    EXPECT_THROW((void)units::custom(au(1), kilograms(1), seconds(NAN)), std::invalid_argument);
    EXPECT_THROW((void)solar.convert<float>(meters(1e-40)), std::invalid_argument);
    EXPECT_THROW((void)solar.restore<units::meter>(1e35f), std::invalid_argument);
}

TEST(UnitsTest, LargeScalesCancelBeforeCubing)
{
    const auto scales = units::normalized(meters(1e150), seconds(1e150));
    EXPECT_DOUBLE_EQ(scales.mass.gm, 1e150);
    EXPECT_DOUBLE_EQ(scales.G(), 1);
    EXPECT_DOUBLE_EQ(scales.scale<d::velocity>(), 1);
}

TEST(UnitsTest, NominalMassScales)
{
    EXPECT_DOUBLE_EQ(solar.convert(1, units::earth_mass), 3.986004e14 / 1.3271244e20);
    EXPECT_DOUBLE_EQ(solar.convert(1, units::jupiter_mass), 1.2668653e17 / 1.3271244e20);
    EXPECT_NEAR(solar.G(), 39.4769264, 1e-6);
    constexpr unit_system earth{units::kilometer, units::earth_mass, units::second};
    EXPECT_DOUBLE_EQ(earth.G(), 398600.4);
    EXPECT_DOUBLE_EQ(earth.convert(1, units::au), 149597870.7);
}
} // namespace
