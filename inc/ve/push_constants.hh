#pragma once

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <syntax/syntax.hh>

namespace qsr::ve {
struct alignas(16) PushConstants final {
    Vec2 offset;
    alignas(16) Vec3 color;
};
} // namespace qsr::ve
