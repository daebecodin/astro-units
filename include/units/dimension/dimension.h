/** @file */
#pragma once

#include <concepts>
#include <cstdint>
#include <ratio>
#include <type_traits>

namespace astro::dimensions
{
namespace detail
{
template <typename> inline constexpr bool is_ratio = false;

template <std::intmax_t N, std::intmax_t D> inline constexpr bool is_ratio<std::ratio<N, D>> = D != 0;

template <typename L, typename M, typename T> struct dimension_impl
{
    using dimension_type = dimension_impl;
    using length = L;
    using mass = M;
    using time = T;
};
} // namespace detail

/**
 * @brief Physical dimension \f$L^a M^b T^c\f$ with rational exponents.
 *
 * Reduce each std::ratio before forming the type so equivalent
 * exponents such as 2/4 and 1/2 identify the same dimension.
 */
template <typename L = std::ratio<0>, typename M = std::ratio<0>, typename T = std::ratio<0>>
    requires(detail::is_ratio<L> && detail::is_ratio<M> && detail::is_ratio<T>)
using dimension = detail::dimension_impl<typename L::type, typename M::type, typename T::type>;

/** Shorthand for integer powers of length, mass and time. */
template <int L, int M, int T> using dim = dimension<std::ratio<L>, std::ratio<M>, std::ratio<T>>;

using dimensionless = dim<0, 0, 0>;
using length = dim<1, 0, 0>;
using mass = dim<0, 1, 0>;
using time = dim<0, 0, 1>;

namespace detail
{
template <typename> inline constexpr bool is_dimension = false;

template <typename L, typename M, typename T>
    requires(is_ratio<L> && is_ratio<M> && is_ratio<T>)
inline constexpr bool is_dimension<dimension_impl<L, M, T>> = std::same_as<dimension_impl<L, M, T>, dimension<L, M, T>>;
} // namespace detail

/** Recognize a canonical dimension, ignoring cv and reference qualifiers. */
template <typename D>
concept dimension_type = detail::is_dimension<std::remove_cvref_t<D>>;

template <typename T>
concept has_dimension = requires { requires dimension_type<typename std::remove_cvref_t<T>::dimension_type>; };

/** Extract the canonical dimension from a dimension, unit or quantity. */
template <has_dimension T> using dimension_of_t = std::remove_cvref_t<typename std::remove_cvref_t<T>::dimension_type>;

template <typename A, typename B>
concept same_dimension = has_dimension<A> && has_dimension<B> && std::same_as<dimension_of_t<A>, dimension_of_t<B>>;

/** All three exponents cancel. */
template <typename T>
concept is_dimensionless = same_dimension<T, dimensionless>;

template <typename T>
concept dimensioned = has_dimension<T> && !is_dimensionless<T>;

/**
 * @brief Multiply dimensions by adding corresponding exponents.
 * @f[
 *     AB = L^{a_1+b_1} M^{a_2+b_2} T^{a_3+b_3}
 * @f]
 */
template <dimension_type A, dimension_type B>
using multiply = dimension<std::ratio_add<typename dimension_of_t<A>::length, typename dimension_of_t<B>::length>,
                           std::ratio_add<typename dimension_of_t<A>::mass, typename dimension_of_t<B>::mass>,
                           std::ratio_add<typename dimension_of_t<A>::time, typename dimension_of_t<B>::time>>;

/** Divide dimensions, \f$A/B = L^{a_1-b_1} M^{a_2-b_2} T^{a_3-b_3}\f$. */
template <dimension_type A, dimension_type B>
using divide = dimension<std::ratio_subtract<typename dimension_of_t<A>::length, typename dimension_of_t<B>::length>,
                         std::ratio_subtract<typename dimension_of_t<A>::mass, typename dimension_of_t<B>::mass>,
                         std::ratio_subtract<typename dimension_of_t<A>::time, typename dimension_of_t<B>::time>>;

/** Rational power, \f$(L^a M^b T^c)^{p/q} = L^{ap/q} M^{bp/q} T^{cp/q}\f$. */
template <dimension_type A, int P, int Q = 1>
    requires(Q != 0)
using power = dimension<std::ratio_multiply<typename dimension_of_t<A>::length, std::ratio<P, Q>>,
                        std::ratio_multiply<typename dimension_of_t<A>::mass, std::ratio<P, Q>>,
                        std::ratio_multiply<typename dimension_of_t<A>::time, std::ratio<P, Q>>>;

/** Reciprocal dimension, \f$A^{-1}\f$. */
template <dimension_type A> using inverse = power<A, -1>;

/** Squared dimension, \f$A^2\f$. */
template <dimension_type A> using squared = power<A, 2>;

/** Cubed dimension, \f$A^3\f$. */
template <dimension_type A> using cubed = power<A, 3>;

/** Nth root, \f$\sqrt[N]{A} = A^{1/N}\f$. */
template <dimension_type A, int N> using root = power<A, 1, N>;

using area = squared<length>;
using volume = cubed<length>;
using frequency = inverse<time>;
using velocity = divide<length, time>;
using acceleration = divide<velocity, time>;

using force = multiply<mass, acceleration>;
using momentum = multiply<mass, velocity>;
using angular_momentum = multiply<length, momentum>;
using energy = multiply<force, length>;
using density = divide<mass, volume>;
using pressure = divide<force, area>;

/** Newtonian gravity, \f$[G] = L^3 M^{-1} T^{-2}\f$. */
using gravitational_constant = divide<volume, multiply<mass, squared<time>>>;
/** Standard gravitational parameter, \f$[\mu] = [GM] = L^3 T^{-2}\f$. */
using gravitational_parameter = multiply<gravitational_constant, mass>;
using specific_energy = divide<energy, mass>;
using specific_angular_momentum = divide<angular_momentum, mass>;
} // namespace astro::dimensions
