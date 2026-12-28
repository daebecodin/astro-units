#pragma once

#include "math/vector/vec_arithmetic.h"
#include "quantity.h"

namespace astro
{
template <typename V>
concept physical_vector = detail::vector<V> && physical_quantity<detail::component_t<V>>;

/** Mixed units use the first coordinate's unit and the common precision. */
template <physical_quantity X, physical_quantity Y>
    requires dimensions::same_dimension<X, Y>
[[nodiscard]] constexpr auto make_vec2(X x, Y y)
{
    using real = std::common_type_t<typename X::value_type, typename Y::value_type>;
    return vec2<quantity<typename X::unit_type, real>>{x, y};
}

template <physical_quantity X, physical_quantity Y, physical_quantity Z>
    requires dimensions::same_dimension<X, Y> && dimensions::same_dimension<X, Z>
[[nodiscard]] constexpr auto make_vec3(X x, Y y, Z z)
{
    using real = std::common_type_t<typename X::value_type, typename Y::value_type, typename Z::value_type>;
    return vec3<quantity<typename X::unit_type, real>>{x, y, z};
}

/** Extract component magnitudes, normalizing dimensionless ratios once. */
[[nodiscard]] constexpr auto value(const physical_vector auto &v)
{
    return detail::map_vector([](auto x) { return x.value(); }, v);
}

/** Return a numerical vector in SI units. */
[[nodiscard]] constexpr auto si(const physical_vector auto &v)
{
    return detail::map_vector([](auto x) { return x.si(); }, v);
}

template <units::unit_type Target, physical_vector V>
    requires dimensions::same_dimension<Target, detail::component_t<V>>
[[nodiscard]] constexpr auto convert(const V &v)
{
    return detail::map_vector([](auto x) { return x.template convert<Target>(); }, v);
}

template <const auto &Target, physical_vector V>
    requires dimensions::same_dimension<decltype(Target), detail::component_t<V>>
[[nodiscard]] constexpr auto convert(const V &v)
{
    return convert<units::unit<Target>>(v);
}
} // namespace astro
