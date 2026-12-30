#pragma once

#include "ve/camera.hh"
#include "ve/object.hh"
#include "ve/renderer.hh"
#include "window.hh"

#include <chrono>

namespace qsr {

class Engine final {
public:
    Engine() {
    }

    auto run() -> void;

    a_inline auto now() noexcept -> void {
        start_ = std::chrono::steady_clock::now();
    };

private:
    auto loadAssets() -> void;
    auto addcube(const Vec3& position) -> void;

    sdl::Window window_{"Quasar", 1280, 720};
    ve::Renderer renderer_{window_};
    ve::Camera camera_{};

    bool running_{true};
    UniquePtr<ve::Model> cube_;
    Vec<ve::Object> objects_;
    std::chrono::steady_clock::time_point start_;
};

}; // namespace qsr
