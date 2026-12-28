#include "astro_units.h"
#include "units/quantity/format.h"

#include <array>
#include <cmath>
#include <format>
#include <gtest/gtest.h>
#include <limits>
#include <stdexcept>
#include <string>

namespace
{
using namespace astro;

/** The time unit is valid but has no symbol, so an angular rate per this unit cannot be printed. */
using unnamed_time = units::quotient_unit<units::meter_t, units::meter_per_second>;

static_assert(std::formattable<quantity<units::kilometer_t>, char>);
static_assert(std::formattable<angular_rate<angle_unit::degree, units::day_t>, char>);
static_assert(!std::formattable<angular_rate<angle_unit::degree, unnamed_time>, char>);
static_assert(!std::formattable<vec3<double>, char>);

template <typename Real> class QuantityFormat : public testing::Test
{
};

using precisions = testing::Types<float, double, long double>;
TYPED_TEST_SUITE(QuantityFormat, precisions);

/** The printed number must be exactly what std::format prints for the raw value. */
TYPED_TEST(QuantityFormat, NamedUnitsMatchTheRawNumber)
{
    using limits = std::numeric_limits<TypeParam>;
    const std::array<TypeParam, 9> values{0,
                                          TypeParam{-0.0},
                                          5,
                                          TypeParam{-1.52366},
                                          TypeParam{6.02e23},
                                          limits::denorm_min(),
                                          limits::max(),
                                          limits::infinity(),
                                          limits::quiet_NaN()};
    for (const auto x : values)
    {
        const quantity<units::au_t, TypeParam> q{x};
        EXPECT_EQ(std::format("{}", q), std::format("{} AU", x));
        EXPECT_EQ(std::format("{:.3f}", q), std::format("{:.3f} AU", x));
        EXPECT_EQ(std::format("{:>+14.2e}", q), std::format("{:>+14.2e} AU", x));
        EXPECT_EQ(std::format("{:*^{}.{}g}", q, 12, 4), std::format("{:*^{}.{}g} AU", x, 12, 4));
    }
}

TYPED_TEST(QuantityFormat, NonfiniteRatiosAndDerivedUnits)
{
    using limits = std::numeric_limits<TypeParam>;
    EXPECT_EQ(std::format("{}", dimensionless<TypeParam>{limits::infinity()}), "inf");
    EXPECT_EQ(std::format("{}", dimensionless<TypeParam>{-limits::infinity()}), "-inf");
    const quantity<units::linear_momentum_si, TypeParam> momentum{limits::quiet_NaN()};
    EXPECT_EQ(std::format("{}", momentum), std::format("{} kg m s^-1", limits::quiet_NaN()));
}

TEST(QuantityFormatText, Examples)
{
    EXPECT_EQ(std::format("{}", kilometers(5)), "5 km");
    EXPECT_EQ(std::format("{:.3f}", au(1.52366)), "1.524 AU");
    EXPECT_EQ(std::format("{:>12.2e}", joules(4.2e33)), "    4.20e+33 J");
    EXPECT_EQ(std::format("{}", meters_per_second_squared(9.81)), "9.81 m/s²");
}

/** Converting an unnamed unit uses SI. A named unit is never converted. */
TEST(QuantityFormatText, DerivedUnits)
{
    EXPECT_EQ(std::format("{}", kilograms(3) * meters(2)), "6 kg m");
    EXPECT_EQ(std::format("{}", kilometers(3) * kilometers(2)), "6e+06 m^2");
    EXPECT_EQ(std::format("{}", quantity<units::hertz>{50}), "50 s^-1");
    using root_volume = units::power<units::meter_t, 3, 2>;
    EXPECT_EQ(std::format("{}", quantity<root_volume>{2}), "2 m^(3/2)");
    EXPECT_EQ(std::format("{:.1f}", kilometers(3) / meters(2)), "1500.0");

    /* 10 solar masses times 1 AU is about 3e42 kg m, which a float cannot hold. */
    const auto large = solar_masses(10.f) * au(1.f);
    EXPECT_THROW((void)std::format("{}", large), std::invalid_argument);
}

TEST(QuantityFormatText, Angles)
{
    EXPECT_EQ(std::format("{}", degrees(720)), "720 deg");
    EXPECT_EQ(std::format("{:.2f}", radians(3.14159)), "3.14 rad");
    EXPECT_EQ(std::format("{}", arcminutes(-30)), "-30 arcmin");
    EXPECT_EQ(std::format("{}", arcseconds(43.f)), "43 arcsec");
    EXPECT_EQ(std::format("{:.4f}", degrees_per_day(0.98561)), "0.9856 deg/day");
    EXPECT_EQ(std::format("{}", radians_per_second(2)), "2 rad/s");
}

TEST(QuantityFormatText, Vectors)
{
    EXPECT_EQ(std::format("{}", au(1, 0, 0)), "(1, 0, 0) AU");
    EXPECT_EQ(std::format("{:6.2f}", kilometers_per_second(-1, 29.78)), "( -1.00,  29.78) km/s");
    EXPECT_EQ(std::format("{}", kilometers(1, 2, 3) / meters(500)), "(2, 4, 6)");
    EXPECT_EQ(std::format("{}", kilometers(1, 2, 3) * kilograms(2)), "(2000, 4000, 6000) kg m");
}

/** Text around and between arguments shows that each formatter resumes at the right position. */
TEST(QuantityFormatText, SeveralArguments)
{
    EXPECT_EQ(std::format("r={} v={} e={}.", au(1, 2, 3), kilometers_per_second(4), dimensionless<>{0.5}),
              "r=(1, 2, 3) AU v=4 km/s e=0.5.");
}
} // namespace
