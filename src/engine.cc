#include "engine.hh"

#include "window.hh"

namespace qsr {

auto Engine::run() -> void {
    while (running_) {
        const sdl::WindowEvents event = window_.pollEvents();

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

        renderer_.drawFrame();
    }

    renderer_.waitIdle(); // You need to do this for RAII to not destroy everything while
                          // resources are still being used
}

}; // namespace qsr
