#include "engine.hh"

#include "glm/ext/quaternion_geometric.hpp"
#include "glm/ext/quaternion_trigonometric.hpp"
#include "glm/geometric.hpp"
#include "syntax/types.hh"
#include "ve/model.hh"
#include "ve/object.hh"
#include "window.hh"

#include <SDL_keyboard.h>
#include <SDL_mouse.h>
#include <SDL_stdinc.h>
#include <chrono>
#include <common/TracySystem.hpp>
#include <memory>
#include <tracy/Tracy.hpp>
#include <tracy/TracyVulkan.hpp>

using qclock = std::chrono::steady_clock;

namespace qsr {

auto Engine::loadAssets() -> void {
    cube_ = std::make_unique<ve::Model>(renderer_.allocator(), ve::makeCube());
    objects_.push_back({cube_.get(), ve::TransformComponent{}});
}

auto Engine::run() -> void {
    tracy::SetThreadName("Main Thread");

    loadAssets();
    now();

    constexpr f32 move_speed = 3.f;
    constexpr f32 mouse_sensitivity = .002f; // Rads per mouse count

    camera_.position = {0.f, 0.f, 3.f};

    SDL_SetRelativeMouseMode(SDL_TRUE);
    SDL_GetRelativeMouseState(nullptr, nullptr);

    auto last_frame = qclock::now();

    ::qlog("Beginning Running", ::LogLevel::Info);

    while (running_) {
        ZoneScopedN("Main loop");

        const sdl::WindowEvents event = window_.pollEvents();
        const auto current_frame = qclock::now();
        const f32 elapsed = std::chrono::duration<f32>(qclock::now() - start_).count();
        const f32 dt = std::chrono::duration<f32>(current_frame - last_frame).count();
        last_frame = current_frame;

        if (event.quit) {
            break;
        }

        if (event.resized) {
            renderer_.resizeWindow();
        }

        if (window_.isMinimized() || window_.framebufferSize().isZero()) {
            window_.waitForEvent(100);
            continue;
        }

        int mouse_x = 0, mouse_y = 0;
        SDL_GetRelativeMouseState(&mouse_x, &mouse_y);

        const Quat yaw =
            glm::angleAxis(-static_cast<f32>(mouse_x) * mouse_sensitivity, Vec3{0.f, 1.f, 0.f});
        const Quat pitch =
            glm::angleAxis(-static_cast<f32>(mouse_y) * mouse_sensitivity, Vec3{1.f, 0.f, 0.f});
        // roll is unnecessary for this kind of camera lol

        Quat next = glm::normalize(yaw * camera_.orientation * pitch);
        if ((next * Vec3{0.f, 1.f, 0.f}).y < 0.f) {
            next = glm::normalize(yaw * camera_.orientation);
        }
        camera_.orientation = next;

        const Uint8* keys = SDL_GetKeyboardState(nullptr);
        const Vec3 forward = camera_.orientation * Vec3{0.f, 0.f, -1.f};
        const Vec3 right = camera_.orientation * Vec3{1.f, 0.f, 0.f};

        Vec3 direction{0.f, 0.f, 0.f};
        if (keys[SDL_SCANCODE_W])
            direction += forward;
        if (keys[SDL_SCANCODE_S])
            direction -= forward;
        if (keys[SDL_SCANCODE_D])
            direction += right;
        if (keys[SDL_SCANCODE_A])
            direction -= right;
        if (keys[SDL_SCANCODE_SPACE])
            direction += Vec3{0.f, 1.f, 0.f};
        if (keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT])
            direction -= Vec3{0.f, 1.f, 0.f};

        if (glm::dot(direction, direction) > 0.f) {
            camera_.position += glm::normalize(direction) * move_speed * dt;
        }

        objects_[0].transform.rotation = glm::angleAxis(elapsed * 4, glm::normalize(Vec3{1, 1, 0}));

        renderer_.drawFrame(objects_, camera_);

        FrameMark;
    }

    renderer_.shutdown();
}

}; // namespace qsr
