#pragma once

#define must_use [[nodiscard]]
#define m_unused [[maybe_unused]]
#define dep [[deprecated]]

#if defined(__clang__) || defined(__GNUC__)
#define no_inline __attribute__((noinline))
#define a_inline __attribute__((always_inline))
#elif defined(_MSC_VER)
#define no_inline __declspec(noinline)
#define a_inline __forceinline
#else
#define no_inline
#define a_inline
#endif
