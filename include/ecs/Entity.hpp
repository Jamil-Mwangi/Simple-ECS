#pragma once

#include <cstdint>
#include <limits>

namespace ecs {

using Entity = std::uint32_t;
inline constexpr Entity NullEntity = std::numeric_limits<Entity>::max();

} // namespace ecs
