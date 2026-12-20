#include "mo2/core/build_info.hpp"

#ifndef MO2_NATIVE_ARCHITECTURE_VERSION
#define MO2_NATIVE_ARCHITECTURE_VERSION "3.0.0-dev"
#endif
#ifndef MO2_ENGINE_VERSION
#define MO2_ENGINE_VERSION "2.0.0-dev"
#endif
#ifndef MO2_LANGUAGE_VERSION
#define MO2_LANGUAGE_VERSION "1.0.4"
#endif
#ifndef MO2_BUILD_TYPE
#define MO2_BUILD_TYPE "unknown"
#endif

#define MO2_STRINGIZE_IMPL(value) #value
#define MO2_STRINGIZE(value) MO2_STRINGIZE_IMPL(value)

#if defined(_MSC_VER)
#define MO2_COMPILER_DESCRIPTION "MSVC " MO2_STRINGIZE(_MSC_VER)
#elif defined(__clang__)
#define MO2_COMPILER_DESCRIPTION "Clang " __clang_version__
#elif defined(__GNUC__)
#define MO2_COMPILER_DESCRIPTION "GCC " __VERSION__
#else
#define MO2_COMPILER_DESCRIPTION "Unknown C++ compiler"
#endif

#if defined(_WIN32)
#define MO2_PLATFORM_DESCRIPTION "Windows"
#elif defined(__APPLE__)
#define MO2_PLATFORM_DESCRIPTION "macOS"
#elif defined(__linux__)
#define MO2_PLATFORM_DESCRIPTION "Linux"
#else
#define MO2_PLATFORM_DESCRIPTION "Unknown"
#endif

namespace mo2 {

const BuildInfo& build_info() noexcept {
#if defined(_MSVC_LANG)
    constexpr int standard = _MSVC_LANG >= 202002L ? 20 : 17;
#else
    constexpr int standard = __cplusplus >= 202002L ? 20 : 17;
#endif

    static constexpr BuildInfo info{
        MO2_NATIVE_ARCHITECTURE_VERSION,
        MO2_ENGINE_VERSION,
        MO2_LANGUAGE_VERSION,
        MO2_COMPILER_DESCRIPTION,
        MO2_BUILD_TYPE,
        MO2_PLATFORM_DESCRIPTION,
        standard
    };
    return info;
}

} // namespace mo2
