#include "astro_units.h"

#include <gtest/gtest.h>
#include <string>
#include <type_traits>

namespace
{
using namespace astro;
namespace d = dimensions;

template <typename A, typename B>
concept addable = requires(A a, B b) { a + b; };

template <typename A, typename B>
concept multipliable = requires(A a, B b) { a * b; };

template <typename V>
concept converts_to_seconds = requires(V v) { convert<units::second>(v); };

template <typename T>
concept mass_factory = requires(T v) { kilograms(v); };

template <typename T>
concept length_factory = requires(T v) { kilometers(v); };

static_assert(!length_factory<decltype(seconds(1))>);
static_assert(!length_factory<decltype(meters_per_second(1, 2))>);
static_assert(!mass_factory<vec2<decltype(kilograms(1))>>);

TEST(QuantityVector, NamedConversions)
{
    constexpr auto v = kilometers_per_second(meters_per_second(-1500.f, 250.f));
    static_assert(std::same_as<decltype(value(v)), vec2<float>>);
    static_assert(value(v) == vec2{-1.5f, 0.25f});
    static_assert(si(v) == vec2{-1500.f, 250.f});
    constexpr auto r = kilometers(1.L, -2.L, 3.L);
    EXPECT_EQ(meters(r), convert<units::meter>(r));
}

TEST(QuantityVector, ConstructionAndLayout)
{
    constexpr auto a = vec3{kilometers(1), kilometers(2), kilometers(3)};
    static_assert(physical_vector<decltype(a)> && physical_vector<decltype((a))>);
    static_assert(a == kilometers(vec3{1, 2, 3}));
    static_assert(a == kilometers(1, 2, 3));
    static_assert(sizeof(a) == sizeof(vec3<double>));
    static_assert(alignof(decltype(a)) == alignof(vec3<double>));
    static_assert(std::is_trivially_copyable_v<decltype(a)>);
    static_assert(std::is_trivial_v<vec3<double>> && std::is_trivial_v<vec2<float>>);
    using planar = decltype(meters(1.f, 2.f));
    static_assert(sizeof(planar) == sizeof(vec2<float>));
    static_assert(alignof(planar) == alignof(vec2<float>));
    static_assert(!mass_factory<vec2<double>>);
    static_assert(!math::vector_component<std::string>);
    EXPECT_EQ(meters(vec2{1, 2}), meters(1, 2));
}

TEST(QuantityVector, MixedUnits)
{
    constexpr auto v = make_vec3(kilometers(1.f), meters(500), meters(250));
    static_assert(std::same_as<decltype(v.x), quantity<units::kilometer_t, double>>);
    static_assert(!converts_to_seconds<decltype(v)>);
    static_assert(!addable<decltype(v), decltype(meters_per_second(1, 2, 3))>);
    static_assert(!addable<decltype(v), decltype(kilometers(1, 2))>);
    static_assert(!multipliable<decltype(v), decltype(v)>);
    static_assert(value(v) == vec3{1., 0.5, 0.25});
    static_assert(si(v) == vec3{1000., 500., 250.});
    EXPECT_EQ(convert<units::meter>(v), meters(1000, 500, 250));
    EXPECT_EQ(make_vec2(meters(1), kilometers(1)), meters(1, 1000));
}

TEST(QuantityVector, ArithmeticAndAssignment)
{
    constexpr auto rate = kilometers_per_second(0, 7.5, 0);
    constexpr auto step = rate * seconds(10);
    static_assert(step == kilometers(0, 75, 0));
    static_assert(step / seconds(10) == rate);
    constexpr auto updated = rate + meters_per_second_squared(1, 0, 0) * seconds(2);
    static_assert(si(updated) == vec3{2., 7500., 0.});
    static_assert(2 * vec2{1., 2.} - vec2{1., 3.} == vec2{1., 1.});
    static_assert(vec2{1, 3} / 2 == vec2{0.5, 1.5});
    auto v = kilometers(1.f, 2.f);
    v += meters(500, 0);
    v -= meters(0, 500);
    v *= 4;
    v /= 2;
    EXPECT_EQ(v, kilometers(3, 3));
    const auto before = v;
    EXPECT_THROW(v += kilometers(1., 1e40), std::invalid_argument);
    EXPECT_EQ(v, before);
    EXPECT_THROW(v /= 0, std::domain_error);
    EXPECT_THROW((void)(v / seconds(0)), std::domain_error);
}

TEST(QuantityVector, Products)
{
    constexpr auto r = kilometers(2, 0, 0);
    constexpr auto v = meters_per_second(0, 3, 0);
    constexpr auto h = cross(r, v);
    static_assert(d::same_dimension<decltype(h.z), d::specific_angular_momentum>);
    static_assert(d::same_dimension<decltype((kilograms(2) * h).z), d::angular_momentum>);
    static_assert(si(h) == vec3{0., 0., 6000.});
    static_assert(dot(r, v).si() == 0);
    static_assert(cross(kilometers(2, 0), meters_per_second(0, 3)).si() == 6000);
    EXPECT_EQ(0.5 * kilograms(2) * dot(v, v), joules(9));
}

TEST(QuantityVector, LengthAndDirection)
{
    constexpr auto v = kilometers(3, 4);
    static_assert(magnitude(v) == kilometers(5));
    static_assert(squared_magnitude(v).si() == 25e6);
    static_assert(normalize(v) == vec2{0.6, 0.8});
    static_assert(distance(kilometers(1, 0, 0), meters(4000, 4000, 0)) == kilometers(5));
    EXPECT_DOUBLE_EQ(magnitude(meters(3e200, 4e200)).value(), 5e200);
    EXPECT_THROW((void)normalize(meters(0, 0, 0)), std::domain_error);
}

TEST(QuantityVector, ProjectionAndRotation)
{
    constexpr auto v = meters_per_second(1, 2, 3);
    static_assert(project(v, kilometers(0, 1, 0)) == meters_per_second(0, 2, 0));
    EXPECT_EQ(project(meters(2, 3), vec2{1., 0.}), meters(2, 0));
    const auto planar = rotate(kilometers(1, 0), degrees(90));
    EXPECT_NEAR(planar.x.value(), 0, 1e-14);
    EXPECT_NEAR(planar.y.value(), 1, 1e-14);
    const auto spatial = rotate(kilometers(1, 0, 0), vec3{0., 0., 1.}, degrees(90));
    EXPECT_NEAR(spatial.y.si(), 1000, 1e-12);
    EXPECT_THROW((void)rotate(v, vec3<double>{}, degrees(90)), std::domain_error);
    EXPECT_THROW((void)project(v, meters(0, 0, 0)), std::domain_error);
}

TEST(QuantityVector, SimulationRoundTrip)
{
    constexpr auto scales = units::custom(kilometers(2), kilograms(1), seconds(4));
    constexpr auto r = kilometers(4, 6, 8);
    constexpr auto numerical = scales.convert<float>(r);
    static_assert(std::same_as<decltype(numerical), const vec3<float>>);
    static_assert(numerical == vec3{2.f, 3.f, 4.f});
    static_assert(scales.restore<units::kilometer>(numerical) == r);
    constexpr auto v = kilometers_per_second(-1, 2);
    static_assert(scales.convert(v) == vec2{-2., 4.});
    EXPECT_EQ(scales.restore<units::meter_per_second>(scales.convert(v)), v);
    EXPECT_THROW((void)units::normalized().convert(r), std::invalid_argument);
    const auto ratios = kilometers(1, 2) / meters(500);
    EXPECT_EQ(units::si.convert(ratios), (vec2{2., 4.}));
}

TEST(QuantityVector, OrbitalElements)
{
    constexpr auto r = kilometers(7000, 0, 0);
    constexpr auto v = kilometers_per_second(0, 7.5, 0);
    constexpr auto mu = constants::earth_gm;
    constexpr auto h = cross(r, v);
    constexpr auto energy = 0.5 * dot(v, v) - mu / magnitude(r);
    constexpr auto axis = -mu / (2 * energy);
    constexpr auto eccentricity = cross(v, h) / mu - normalize(r);
    static_assert(d::same_dimension<decltype(energy), d::specific_energy>);
    static_assert(d::same_dimension<decltype(axis), d::length>);
    EXPECT_NEAR(axis.convert<units::kilometer>().value(), 6915.84, 0.01);
    EXPECT_NEAR(eccentricity.x, -0.0121686, 1e-6);
    EXPECT_EQ(eccentricity.y, 0);
    EXPECT_EQ(eccentricity.z, 0);
}
} // namespace
