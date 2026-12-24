#pragma once

#include <syntax/syntax.hh>

namespace qsr::ve {

struct QueueFamilyIndices final {
    Option<u32> graphics{};
    Option<u32> present{};
    Option<u32> compute{};
    Option<u32> transfer{};

    must_use a_inline constexpr auto isComplete() const noexcept -> bool {
        return graphics.has_value() && compute.has_value() && graphics.has_value();
    }
};

}; // namespace qsr::ve
