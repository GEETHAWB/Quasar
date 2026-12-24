#pragma once

#include <SDL.h>
#include <string_view>
#include <syntax/syntax.hh>
#include <vulkan/vulkan.hpp>

namespace qsr::sdl {

struct Extent2D final {
    u32 width{0};
    u32 height{0};

    must_use constexpr auto isZero() const noexcept -> bool {
        return width == 0 || height == 0;
    }
};

// TODO: Event queue, event loop, all that good stuff
struct WindowEvents final {
    bool quit{false};
    bool resized{false};
};

class Window final {
public:
    Window(std::string_view title, i32 width, i32 height);
    ~Window() noexcept;

    Window(const Window&) = delete;
    auto operator=(const Window&) -> Window& = delete;

    auto pollEvents() -> WindowEvents;
    auto waitForEvent(int timeoutMs) noexcept -> void;

    must_use auto framebufferSize() const noexcept -> Extent2D;
    must_use auto isMinimized() const noexcept -> bool;

    // Returns a non-owning pointer for the renderer
    must_use auto nativeHandle() const noexcept -> SDL_Window* {
        return this->window_;
    }

private:
    SDL_Window* window_{nullptr};
};

}; // namespace qsr::sdl
