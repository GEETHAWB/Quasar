#pragma once

#include "ve/renderer.hh"
#include "window.hh"

namespace qsr {

class Engine final {
public:
    Engine() {
    }

    auto run() -> void;

private:
    auto loadAssets() -> void;

    sdl::Window window_{"Quasar", 1280, 720};
    ve::Renderer renderer_{window_};

    bool running_{true};
};

}; // namespace qsr
