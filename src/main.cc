#include "engine.hh"

#include <syntax/syntax.hh>

auto main() -> int {
    try {
        qsr::Engine engine;
        engine.run();
    } catch (const std::exception& e) {
        ::qlog(std::format("Quasar: {}", e.what()), LogLevel::Error);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
