#include "window.hh"

#include "syntax/except.hh"

#include <SDL.h>
#include <SDL_events.h>
#include <SDL_video.h>
#include <SDL_vulkan.h>
#include <syntax/syntax.hh>

namespace qsr::sdl {

Window::Window(std::string_view title, int width, int height) {
    // Users aren't creating windows so we can skip some checks
    if (SDL_Init(SDL_INIT_VIDEO) != 0)
        throw RuntimeError("SDL_Init failed: {}", SDL_GetError());

    const qsr::String windowTitle{title};

    window_ = SDL_CreateWindow(windowTitle.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                               width, height,
                               SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);

    ::qlog("SDL Window Created", ::LogLevel::Success);

    if (window_ == nullptr) {
        const qsr::String error = SDL_GetError();
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        throw RuntimeError("SDL_CreateWindow failed: {}", error);
    }
}

auto Window::isMinimized() const noexcept -> bool {
    return (SDL_GetWindowFlags(window_) & SDL_WINDOW_MINIMIZED) != 0;
}

auto Window::framebufferSize() const noexcept -> Extent2D {
    static int w = 0, h = 0;

    SDL_Vulkan_GetDrawableSize(window_, &w, &h);

    return Extent2D{static_cast<u32>(w > 0 ? w : 0), static_cast<u32>(h > 0 ? h : 0)};
}

auto Window::pollEvents() -> WindowEvents {
    WindowEvents out{};
    SDL_Event event{};

    while (SDL_PollEvent(&event)) {
        switch (event.type) {
            case SDL_QUIT:
                out.quit = true;
                break;

            case SDL_WINDOWEVENT:
                if (event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)
                    out.resized = true;
                break;
        }
    }

    return out;
}

auto Window::waitForEvent(int timeoutMs) noexcept -> void {
    SDL_WaitEventTimeout(nullptr, timeoutMs);
}

Window::~Window() noexcept {
    if (window_ != nullptr)
        SDL_DestroyWindow(this->window_);
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

} // namespace qsr::sdl
