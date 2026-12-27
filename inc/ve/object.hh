#pragma once

#include "glm/ext/quaternion_geometric.hpp"
#include "glm/ext/quaternion_trigonometric.hpp"
#include "model.hh"

#include <glm/gtc/quaternion.hpp>
#include <syntax/syntax.hh>

namespace qsr::ve {

class TransformComponent final {
public:
    Mat4 matrix() const {
        return glm::translate(glm::mat4(1.0f), translation) * glm::mat4_cast(rotation) *
               glm::scale(glm::mat4(1.f), scale);
    }

    // Quaternion + Vec3 translation vector pair instead of gross ass "affine translation matrix"
    // bullshit
    Vec3 translation{};
    Quat rotation{1.f, 0.f, 0.f, 0.f};
    Vec3 scale{1.f, 1.f, 1.f};

private:
    auto rotateWorld(f32 angle, const Vec3& axis) -> void {
        // Quaternions must be normalized before being multiplied
        rotation = glm::normalize(glm::angleAxis(angle, axis) * rotation);
    }

    auto rotateLocal(f32 angle, const Vec3& axis) -> void {
        // Same here
        rotation = glm::normalize(rotation * glm::angleAxis(angle, axis));
    }
};

struct Object final {
    Model* model{};
    TransformComponent transform;
};

} // namespace qsr::ve
