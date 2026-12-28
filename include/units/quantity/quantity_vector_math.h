#pragma once

#include "math/vector/vec.h"
#include "quantity_math.h"
#include "quantity_vector.h"
#include "units/angle/angle.h"

namespace astro::math::vec
{
namespace detail
{
/** Enable mixed physical and numerical products without replacing the numerical overloads. */
template <typename A, typename B>
concept physical_pair = vector_component<A> && vector_component<B> && (physical_quantity<A> || physical_quantity<B>);

template <typename Q, typename V> constexpr auto rotated_components(const V &v)
{
    using unit = typename Q::unit_type;
    using base = astro::detail::magnitude_unit<unit>;
    return astro::detail::map_vector([](auto x) { return quantity<base, decltype(x)>{x}.template convert<unit>(); }, v);
}
} // namespace detail

/** Dot product a · b = Σ aᵢ bᵢ. */
template <typename A, typename B>
    requires detail::physical_pair<A, B>
[[nodiscard]] constexpr auto dot(const vec2<A> &a, const vec2<B> &b)
{
    const auto &[ax, ay] = a;
    const auto &[bx, by] = b;
    return ax * bx + ay * by;
}

template <typename A, typename B>
    requires detail::physical_pair<A, B>
[[nodiscard]] constexpr auto dot(const vec3<A> &a, const vec3<B> &b)
{
    const auto &[ax, ay, az] = a;
    const auto &[bx, by, bz] = b;
    return ax * bx + ay * by + az * bz;
}

/** Signed planar cross product aₓ bᵧ − aᵧ bₓ. */
template <typename A, typename B>
    requires detail::physical_pair<A, B>
[[nodiscard]] constexpr auto cross(const vec2<A> &a, const vec2<B> &b)
{
    const auto &[ax, ay] = a;
    const auto &[bx, by] = b;
    return ax * by - ay * bx;
}

/** Right-handed product a × b, carrying the product of component units. */
template <typename A, typename B>
    requires detail::physical_pair<A, B>
[[nodiscard]] constexpr auto cross(const vec3<A> &a, const vec3<B> &b)
{
    const auto &[ax, ay, az] = a;
    const auto &[bx, by, bz] = b;
    return vec3{ay * bz - az * by, az * bx - ax * bz, ax * by - ay * bx};
}

/** Squared length |v|² = v · v. */
[[nodiscard]] constexpr auto squared_magnitude(const physical_vector auto &v)
{
    return dot(v, v);
}

/** Euclidean length √(Σ xᵢ²), scaled to avoid intermediate overflow. */
template <physical_vector V> [[nodiscard]] constexpr auto magnitude(const V &v)
{
    if constexpr (astro::detail::spatial<V>)
    {
        const auto &[x, y, z] = v;
        return astro::hypot(x, y, z);
    }
    else
    {
        const auto &[x, y] = v;
        return astro::hypot(x, y);
    }
}

/** Separation |a − b| in the first vector's unit. */
template <physical_vector A, physical_vector B>
    requires requires(A a, B b) { a - b; }
[[nodiscard]] constexpr auto distance(const A &a, const B &b)
{
    return magnitude(a - b);
}

/** Numerical unit direction v / |v|. */
[[nodiscard]] constexpr auto normalize(const physical_vector auto &v)
{
    const auto length = magnitude(v).value();
    detail::check_normalization_length(length);
    return astro::value(v) / length;
}

/** Projection (a · u)u onto the unit direction u of b. */
template <physical_vector A, astro::detail::same_size_vectors<A> B>
    requires(physical_vector<B> || floating_point<astro::detail::component_t<B>>)
[[nodiscard]] constexpr auto project(const A &a, const B &b)
{
    const auto direction = normalize(b);
    return direction * dot(a, direction);
}

/** Counterclockwise rotation through the tagged angle θ. */
template <physical_quantity Q, angle_unit U, floating_point R>
[[nodiscard]] constexpr auto rotate(const vec2<Q> &v, angle<U, R> theta)
{
    using real = std::common_type_t<typename Q::value_type, R>;
    const auto [x, y] = astro::value(v);
    return detail::rotated_components<Q>(rotate<real>(x, y, theta.radians()));
}

/** Rodrigues rotation around a nonzero numerical axis, preserving the vector unit. */
template <physical_quantity Q, arithmetic T, angle_unit U, floating_point R>
[[nodiscard]] constexpr auto rotate(const vec3<Q> &v, const vec3<T> &axis, angle<U, R> theta)
{
    using real = std::common_type_t<typename Q::value_type, T, R>;
    const auto [x, y, z] = astro::value(v);
    const auto &[kx, ky, kz] = axis;
    return detail::rotated_components<Q>(rotate<real>(x, y, z, kx, ky, kz, theta.radians()));
}
} // namespace astro::math::vec

namespace astro
{
using math::vec::cross;
using math::vec::distance;
using math::vec::dot;
using math::vec::magnitude;
using math::vec::normalize;
using math::vec::project;
using math::vec::rotate;
using math::vec::squared_magnitude;
} // namespace astro
