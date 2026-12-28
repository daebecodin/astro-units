/** @file
 * Make common::throw_if() available as astro::throw_if().
 */
#pragma once

#include "common/throw_if.h"

namespace astro
{
/*
 * It belongs to `astro` and not to `astro::detail`. Most nested namespaces have a `detail` of their
 * own, which would hide it, so every call would need the full name.
 */
using common::throw_if;
} // namespace astro
