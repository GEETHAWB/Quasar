#pragma once

#include "glm/ext/matrix_transform.hpp"
#include "glm/ext/quaternion_common.hpp"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <syntax/syntax.hh>

namespace qsr::ve {
struct Camera final {
    Vec3 position{};
    // Needs a good initial rotation, hence the identity
    Quat orientation = glm::identity<Quat>();

    f32 fov_y = glm::radians(60.f);
    f32 near_z = 0.1f, far_z = 100.f;

    auto view() const -> Mat4 {
        return glm::mat4_cast(glm::conjugate(orientation)) * glm::translate(Mat4(1.0f), -position);
    }

    auto projection(f32 aspect) const -> Mat4 {
        Mat4 p = glm::perspective(fov_y, aspect, near_z, far_z);
        p[1][1] *= -1.f;
        return p;
    }
};
} // namespace qsr::ve
