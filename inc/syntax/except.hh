#pragma once

#include <format>
#include <stdexcept>
#include <utility>

namespace qsr {

template <typename Base> class FormattedError : public Base {
public:
    using Base::Base;

    // C++ template magic
    template <typename... Args>
    explicit FormattedError(std::format_string<Args...> format, Args&&... args)
        : Base(std::format(format, std::forward<Args>(args)...)) {
    }
};

using RuntimeError = FormattedError<std::runtime_error>;
using RangeError = FormattedError<std::range_error>;
using OverflowError = FormattedError<std::overflow_error>;
using UnderflowError = FormattedError<std::underflow_error>;

// Logic errors
using LogicError = FormattedError<std::logic_error>;
using InvalidArgument = FormattedError<std::invalid_argument>;
using DomainError = FormattedError<std::domain_error>;
using LengthError = FormattedError<std::length_error>;
using OutOfRange = FormattedError<std::out_of_range>;

} // namespace qsr
