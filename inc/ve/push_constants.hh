#pragma once

#include <syntax/syntax.hh>

namespace qsr::ve {
struct PushConstants final {
    // Stands for model-view-projection
    Mat4 mvp{1.f};
};
} // namespace qsr::ve
