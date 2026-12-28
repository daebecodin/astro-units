#pragma once

#include "vec2.h"
#include "vec3.h"

#include <functional>
#include <stdexcept>

namespace astro
{
namespace detail
{
template <typename V> using component_t = decltype(std::remove_cvref_t<V>::x);

template <typename V>
concept vector = std::same_as<std::remove_cvref_t<V>, vec2<component_t<V>>> ||
                 std::same_as<std::remove_cvref_t<V>, vec3<component_t<V>>>;

template <typename V>
concept spatial = vector<V> && std::same_as<std::remove_cvref_t<V>, vec3<component_t<V>>>;

template <typename A, typename B>
concept same_size_vectors = vector<A> && vector<B> && (spatial<A> == spatial<B>);

template <math::vector_component S> constexpr void check_vector_divisor(S divisor)
{
    const bool zero = divisor == S{};
    if (zero)
    {
        throw std::domain_error("Cannot divide a vector by zero");
    }
}

/** Apply a scalar operation independently to corresponding coordinates. */
template <typename F, vector V, typename... Others>
    requires(same_size_vectors<V, Others> && ...)
[[nodiscard]] constexpr auto map_vector(F operation, const V &v, const Others &...others)
{
    if constexpr (spatial<V>)
    {
        return vec3{operation(v.x, others.x...), operation(v.y, others.y...), operation(v.z, others.z...)};
    }
    else
    {
        return vec2{operation(v.x, others.x...), operation(v.y, others.y...)};
    }
}
} // namespace detail

template <detail::vector V> [[nodiscard]] constexpr auto operator+(const V &v)
{
    return v;
}

template <detail::vector V> [[nodiscard]] constexpr auto operator-(const V &v)
{
    return detail::map_vector(std::negate<>{}, v);
}

template <detail::vector A, detail::same_size_vectors<A> B>
    requires requires(A a, B b) { a.x + b.x; }
[[nodiscard]] constexpr auto operator+(const A &a, const B &b)
{
    return detail::map_vector(std::plus<>{}, a, b);
}

template <detail::vector A, detail::same_size_vectors<A> B>
    requires requires(A a, B b) { a.x - b.x; }
[[nodiscard]] constexpr auto operator-(const A &a, const B &b)
{
    return detail::map_vector(std::minus<>{}, a, b);
}

template <detail::vector V, math::vector_component S>
    requires requires(V v, S s) { v.x * s; }
[[nodiscard]] constexpr auto operator*(const V &v, S scale)
{
    return detail::map_vector([scale](auto x) { return x * scale; }, v);
}

template <math::vector_component S, detail::vector V>
    requires requires(V v, S s) { s * v.x; }
[[nodiscard]] constexpr auto operator*(S scale, const V &v)
{
    return detail::map_vector([scale](auto x) { return scale * x; }, v);
}

template <detail::vector V, math::vector_component S>
    requires requires(V v, S s) { v.x / s; }
[[nodiscard]] constexpr auto operator/(const V &v, S divisor)
{
    detail::check_vector_divisor(divisor);
    constexpr bool integral_ratio = std::integral<detail::component_t<V>> && std::integral<S>;
    if constexpr (integral_ratio)
    {
        return v / static_cast<double>(divisor);
    }
    else
    {
        return detail::map_vector([divisor](auto x) { return x / divisor; }, v);
    }
}

template <detail::vector A, detail::same_size_vectors<A> B>
    requires requires(A a, B b) { a.x == b.x; }
[[nodiscard]] constexpr bool operator==(const A &a, const B &b)
{
    const bool equal_xy = a.x == b.x && a.y == b.y;
    if constexpr (detail::spatial<A>)
    {
        return equal_xy && a.z == b.z;
    }
    return equal_xy;
}

/** Build the updated vector before assignment so failed conversions leave it unchanged. */
template <detail::vector A, detail::same_size_vectors<A> B>
    requires requires(A a, B b) { a.x += b.x; }
constexpr A &operator+=(A &a, const B &b)
{
    return a = detail::map_vector([](auto x, auto y) { return x += y; }, a, b);
}

template <detail::vector A, detail::same_size_vectors<A> B>
    requires requires(A a, B b) { a.x -= b.x; }
constexpr A &operator-=(A &a, const B &b)
{
    return a = detail::map_vector([](auto x, auto y) { return x -= y; }, a, b);
}

template <detail::vector V, math::vector_component S>
    requires requires(V v, S s) { v.x *= s; }
constexpr V &operator*=(V &v, S scale)
{
    return v = detail::map_vector([scale](auto x) { return x *= scale; }, v);
}

template <detail::vector V, math::vector_component S>
    requires requires(V v, S s) { v.x /= s; }
constexpr V &operator/=(V &v, S divisor)
{
    detail::check_vector_divisor(divisor);
    return v = detail::map_vector([divisor](auto x) { return x /= divisor; }, v);
}
} // namespace astro
