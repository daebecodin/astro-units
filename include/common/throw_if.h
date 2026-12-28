/** @file
 * Check a precondition in one line.
 * This header needs only the standard library, so every library in this repository can include it.
 */
#pragma once

#include <concepts>
#include <exception>
#include <stdexcept>

namespace common
{
namespace detail
{
/**
 * Create and throw the error in a function of its own.
 *
 * Creating an exception takes a lot of machine code. Inside a hot loop, that code gets in the way
 * of the compiler even if the check never fails. `noinline` keeps it out of the caller, and `cold`
 * tells the compiler that this call is unlikely. Compilers that do not know these attributes ignore
 * them.
 *
 * Integrators run several checks per step, so time them before changing this function. The effect
 * shows with very few bodies, where a step takes less than a microsecond.
 */
template <class Error> [[noreturn, gnu::noinline, gnu::cold]] constexpr void raise(const char *message)
{
    throw Error(message);
}
} // namespace detail

/**
 * Throw `Error` with `message` if `failed` is true.
 *
 *     throw_if(ids.empty(), "Empty particle selection");
 *     throw_if<std::out_of_range>(index >= size, "Unknown trajectory frame");
 *
 * Pass the condition that describes the problem, exactly as you would write it in
 * `if (...) { throw ...; }`. The default error is std::invalid_argument, the most common one here.
 *
 * - Both arguments are evaluated on every call. `message` is a pointer to fixed text, so passing it
 *   costs nothing. Keep an `if` when the text has to be built, as with std::format, or when it is
 *   only valid after the failure.
 * - An std::optional does not convert to bool here. Write `value.has_value()` or `!value`.
 * - A check that passes costs one comparison, so it can be used inside a hot loop.
 * - It works during constant evaluation, where a failure is a compile error.
 */
template <std::derived_from<std::exception> Error = std::invalid_argument>
    requires std::constructible_from<Error, const char *>
constexpr void throw_if(bool failed, const char *message)
{
    if (failed)
    {
        detail::raise<Error>(message);
    }
}
} // namespace common
