#include "engine.hh"

#include "glm/ext/quaternion_trigonometric.hpp"
#include "ve/model.hh"
#include "ve/object.hh"
#include "window.hh"

#include <chrono>
#include <memory>

namespace qsr {

auto Engine::loadAssets() -> void {
    cube_ = std::make_unique<ve::Model>(renderer_.allocator(), ve::makeCube());
    objects_.push_back({cube_.get(), ve::TransformComponent{}});
}

auto Engine::run() -> void {
    this->loadAssets();
    this->now();

    ::qlog("Beginning Running", ::LogLevel::Info);

    while (running_) {
        const sdl::WindowEvents event = window_.pollEvents();
        const f32 elapsed =
            std::chrono::duration<f32>(std::chrono::steady_clock::now() - start_).count();

        if (event.quit) {
            break;
        }

        // TODO:
        if (event.resized) {
            renderer_.resizeWindow();
        }

        if (window_.isMinimized() || window_.framebufferSize().isZero()) {
            window_.waitForEvent(100);
            continue;
        }
        objects_[0].transform.rotation = glm::angleAxis(elapsed, glm::normalize(Vec3{1, 1, 0}));

        renderer_.drawFrame(objects_);
    }

    renderer_.waitIdle(); // You need to do this for RAII to not destroy everything while
                          // resources are still being used
}

}; // namespace qsr
