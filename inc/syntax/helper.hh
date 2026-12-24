#pragma once

#include "attributes.hh"
#include "types.hh"

#include <chrono>
#include <print>

namespace {

enum class Time {
    Secs,
    Millis,
    Micros,
    Nanos,
};

template <typename Clock, typename StartDuration, typename EndDuration>
must_use auto inline elapsed(const std::chrono::time_point<Clock, StartDuration>& start,
                             const std::chrono::time_point<Clock, EndDuration>& end, ::Time unit)
    -> qsr::f32 {
    const auto duration = end - start;

    switch (unit) {
        case Time::Secs:
            return std::chrono::duration<qsr::f32>(duration).count();
        case Time::Millis:
            return std::chrono::duration<qsr::f32, std::milli>(duration).count();
        case Time::Micros:
            return std::chrono::duration<qsr::f32, std::micro>(duration).count();
        case Time::Nanos:
            return std::chrono::duration<qsr::f32, std::nano>(duration).count();
    }

    return 0.0;
}

// Can't not have swag when printing to the terminal
constexpr std::string_view reset = "\033[0m";
constexpr std::string_view cyan = "\033[36m";
constexpr std::string_view green = "\033[32m";
constexpr std::string_view yellow = "\033[33m";
constexpr std::string_view red = "\033[31m";
constexpr std::string_view gray = "\033[90m";

enum class LogLevel {
    Info,
    Warn,
    Debug,
    Error,
    Success,
    Fatal,
};

inline auto qlog(std::string_view message, LogLevel level) -> void {
    switch (level) {
        case LogLevel::Info:
            std::println("{}[INFO]{} {}", gray, reset, message);
            break;
        case LogLevel::Warn:
            std::println("{}[WARN]{} {}", yellow, reset, message);
            break;
        case LogLevel::Debug:
            // std::println("{}[DEBG]{} {}", cyan, reset, message);
            break;
        case LogLevel::Error:
            std::println("{}[FAIL]{} {}", red, reset, message);
            break;
        case LogLevel::Fatal:
            std::println("{}[FATL]{} {}", red, reset, message);
            break;
        case LogLevel::Success:
            std::println("{}[ OK ]{} {}", green, reset, message);
    }
}

} // namespace
