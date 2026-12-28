#include "math/throw_if.h"

#include <gtest/gtest.h>
#include <stdexcept>
#include <type_traits>

namespace
{
using astro::throw_if;

/** Usable at compile time as long as the check passes. */
constexpr int checked_index(int index, int size)
{
    throw_if<std::out_of_range>(index >= size, "Unknown index");
    return index;
}
static_assert(checked_index(1, 2) == 1);

TEST(ThrowIf, PassingCheckDoesNothing)
{
    EXPECT_NO_THROW(throw_if(false, "unused"));
    EXPECT_NO_THROW(throw_if<std::logic_error>(false, "unused"));
}

TEST(ThrowIf, FailingCheckThrowsTheDefaultErrorWithItsMessage)
{
    try
    {
        throw_if(true, "Empty particle selection");
        FAIL() << "nothing was thrown";
    }
    catch (const std::invalid_argument &error)
    {
        EXPECT_STREQ(error.what(), "Empty particle selection");
    }
}

/** The exact type matters: callers catch std::out_of_range and std::domain_error separately. */
TEST(ThrowIf, FailingCheckThrowsExactlyTheRequestedType)
{
    try
    {
        (void)checked_index(2, 2);
        FAIL() << "nothing was thrown";
    }
    catch (const std::exception &error)
    {
        EXPECT_EQ(typeid(error), typeid(std::out_of_range));
        EXPECT_STREQ(error.what(), "Unknown index");
    }
}

template <class Error>
concept usable_error = requires { throw_if<Error>(true, ""); };
static_assert(usable_error<std::domain_error>);
static_assert(!usable_error<int>, "only exceptions can be thrown");
static_assert(!usable_error<std::exception>, "the error must keep the message");
} // namespace
