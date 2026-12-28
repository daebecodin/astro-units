/** @file
 * Check that numeric helpers agree between constant evaluation and runtime.
 */
#include "math/numeric/numerical.h"

#include <cmath>
#include <concepts>
#include <cstdint>
#include <gtest/gtest.h>
#include <limits>

namespace
{
using namespace astro;

template <typename real> class NumericalTest : public ::testing::Test
{
};

using Scalars = ::testing::Types<float, double, long double>;
TYPED_TEST_SUITE(NumericalTest, Scalars);

/** Hide a value from the optimizer so that the runtime branch is really taken. */
template <typename T> T at_runtime(T value)
{
    volatile T hidden = value;
    return hidden;
}

TYPED_TEST(NumericalTest, FiniteRejectsNaNAndInfinity)
{
    using real = TypeParam;
    using limits = std::numeric_limits<real>;
    static_assert(numeric::finite(real{0}));
    static_assert(numeric::finite(-real{0}));
    static_assert(numeric::finite(limits::max()));
    static_assert(numeric::finite(limits::lowest()));
    static_assert(numeric::finite(limits::denorm_min()));
    static_assert(!numeric::finite(limits::infinity()));
    static_assert(!numeric::finite(-limits::infinity()));
    static_assert(!numeric::finite(limits::quiet_NaN()));

    for (const real value : {real{0}, -real{0}, limits::max(), limits::lowest(), limits::denorm_min()})
    {
        EXPECT_TRUE(numeric::finite(at_runtime(value))) << value;
    }
    for (const real value : {limits::infinity(), -limits::infinity(), limits::quiet_NaN()})
    {
        EXPECT_FALSE(numeric::finite(at_runtime(value))) << value;
    }
}

TYPED_TEST(NumericalTest, AbsoluteValueClearsTheSign)
{
    using real = TypeParam;
    using limits = std::numeric_limits<real>;
    static_assert(numeric::absolute_value(real{-2.5}) == real{2.5});
    static_assert(numeric::absolute_value(real{2.5}) == real{2.5});
    static_assert(numeric::absolute_value(limits::lowest()) == limits::max());
    static_assert(numeric::absolute_value(-limits::denorm_min()) == limits::denorm_min());
    static_assert(numeric::absolute_value(-limits::infinity()) == limits::infinity());

    /* −0 equals 0, so only the sign bit shows whether it was cleared. */
    constexpr real zero = numeric::absolute_value(-real{0});
    EXPECT_FALSE(std::signbit(zero));
    EXPECT_FALSE(std::signbit(numeric::absolute_value(at_runtime(-real{0}))));

    constexpr real undefined = numeric::absolute_value(limits::quiet_NaN());
    EXPECT_TRUE(std::isnan(undefined));
    EXPECT_TRUE(std::isnan(numeric::absolute_value(at_runtime(limits::quiet_NaN()))));

    for (const real value : {real{2.5}, limits::max(), limits::denorm_min(), limits::infinity()})
    {
        EXPECT_EQ(numeric::absolute_value(at_runtime(value)), value);
        EXPECT_EQ(numeric::absolute_value(at_runtime(-value)), value);
    }
}

template <typename integer> class IntegerNumericalTest : public ::testing::Test
{
};

using Integers = ::testing::Types<std::int8_t, short, int, long, long long>;
TYPED_TEST_SUITE(IntegerNumericalTest, Integers);

TYPED_TEST(IntegerNumericalTest, IntegersAreFiniteAndKeepTheirType)
{
    using integer = TypeParam;
    constexpr integer largest = std::numeric_limits<integer>::max();
    constexpr integer smallest = std::numeric_limits<integer>::min();
    static_assert(numeric::finite(largest) && numeric::finite(smallest));
    EXPECT_TRUE(numeric::finite(at_runtime(smallest)));

    static_assert(std::same_as<decltype(numeric::absolute_value(largest)), integer>);
    constexpr integer negative = -largest; /* The most negative integer has no positive counterpart. */
    static_assert(numeric::absolute_value(negative) == largest);
    static_assert(numeric::absolute_value(integer{0}) == 0);
    EXPECT_EQ(numeric::absolute_value(at_runtime(negative)), largest);
    EXPECT_EQ(numeric::absolute_value(at_runtime(largest)), largest);
}

/** Integers calculate in double, as in <cmath>. Floating-point types keep their precision. */
TEST(FloatingTypeTest, OnlyIntegersBecomeDouble)
{
    static_assert(std::same_as<numeric::floating_type<int>, double>);
    static_assert(std::same_as<numeric::floating_type<const long long>, double>);
    static_assert(std::same_as<numeric::floating_type<float>, float>);
    static_assert(std::same_as<numeric::floating_type<const long double>, long double>);
}

TYPED_TEST(NumericalTest, UnderflowMeansANonzeroValueWasLost)
{
    using real = TypeParam;
    constexpr real smallest = std::numeric_limits<real>::denorm_min();
    static_assert(numeric::underflowed(smallest, real{0}));
    static_assert(numeric::underflowed(-smallest, -real{0}));
    static_assert(!numeric::underflowed(real{0}, real{0}));
    static_assert(!numeric::underflowed(real{1}, smallest));

    const real half = at_runtime(smallest) / 2;
    EXPECT_TRUE(numeric::underflowed(at_runtime(smallest), half));
}
} // namespace
