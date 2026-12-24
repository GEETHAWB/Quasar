#pragma once

// This is why I'm doing this
#include "glm/ext/matrix_double2x2.hpp"
#include "glm/ext/matrix_double3x3.hpp"
#include "glm/ext/matrix_double4x4.hpp"
#include "glm/ext/matrix_float2x2.hpp"
#include "glm/ext/matrix_float3x3.hpp"
#include "glm/ext/matrix_float4x4.hpp"
#include "glm/ext/vector_double2.hpp"
#include "glm/ext/vector_double3.hpp"
#include "glm/ext/vector_double4.hpp"
#include "glm/ext/vector_float2.hpp"
#include "glm/ext/vector_float3.hpp"
#include "glm/ext/vector_float4.hpp"
#include "glm/ext/vector_int2.hpp"
#include "glm/ext/vector_int3.hpp"
#include "glm/ext/vector_int4.hpp"
#include "glm/ext/vector_uint2.hpp"
#include "glm/ext/vector_uint3.hpp"
#include "glm/ext/vector_uint4.hpp"
#include "glm/fwd.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace qsr {

static constexpr std::uint32_t framesInFlight = 2;
constexpr float epsilon = 1.0e-6f;

// Signed integers
using i8 = std::int8_t;
using i16 = std::int16_t;
using i32 = std::int32_t;
using i64 = std::int64_t;

// Unsigned integers
using u8 = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;
using u64 = std::uint64_t;

// Pointer-sized integers
using isize = std::ptrdiff_t;
using usize = std::size_t;
using iptr = std::intptr_t;
using uptr = std::uintptr_t;

// Floating-point
using f32 = float;
using f64 = double;

// Other standard types
using byte = std::byte;

// Strings
using String = std::string;
using Str = const char*;

// List types
template <typename T> using Vec = std::vector<T>;
template <typename T, usize N> using Arr = std::array<T, N>;

// Optional
template <typename T> using Option = std::optional<T>;

// Variant
template <typename... T> using Variant = std::variant<T...>;

// Expected
template <typename T, typename E> using Result = std::expected<T, E>;

// Ptr types
template <typename T, typename Deleter = std::default_delete<T>>
using UniquePtr = std::unique_ptr<T, Deleter>;
template <typename T> using SharedPtr = std::shared_ptr<T>;
template <typename T> using WeakPtr = std::weak_ptr<T>;

// GLM
// Vectors
using Vec2 = glm::vec2;
using Vec3 = glm::vec3;
using Vec4 = glm::vec4;
using DVec2 = glm::dvec2;
using DVec3 = glm::dvec3;
using DVec4 = glm::dvec4;
using IVec2 = glm::ivec2;
using IVec3 = glm::ivec3;
using IVec4 = glm::ivec4;
using UVec2 = glm::uvec2;
using UVec3 = glm::uvec3;
using UVec4 = glm::uvec4;

// Matricies
using Mat2 = glm::mat2;
using Mat3 = glm::mat3;
using Mat4 = glm::mat4;
using DMat2 = glm::dmat2;
using DMat3 = glm::dmat3;
using DMat4 = glm::dmat4;

// Quaternions
using Quat = glm::quat;
using DQuat = glm::dquat;

} // namespace qsr
