/** @file */
#pragma once

#include <concepts>
#include <type_traits>

namespace astro::math
{
/** Floating-point scalars for physical calculations. */
template <typename T>
concept floating_point = std::floating_point<T>;

/** Storage and predicates also accept integral types. */
template <typename T>
concept arithmetic = std::integral<T> || floating_point<T>;

template <typename T> inline constexpr bool enable_vector_component = false;

template <typename T>
concept vector_component = arithmetic<T> || enable_vector_component<std::remove_cvref_t<T>>;
} // namespace astro::math
