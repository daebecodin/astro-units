#pragma once

#include "math/concepts.h"

namespace astro
{
template <math::vector_component real> struct vec3
{
    real x, y, z;
};
} // namespace astro
