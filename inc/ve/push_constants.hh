#pragma once

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <syntax/syntax.hh>

namespace qsr::ve {
struct PushConstants final {
    // Stands for model-view-projection
    Mat4 mvp{1.f};
};
} // namespace qsr::ve
