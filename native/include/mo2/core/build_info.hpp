#pragma once

#include <string_view>

namespace mo2 {

/**
 * Immutable build metadata for diagnostics, bug reports and native tooling.
 *
 * The values describe the binary that is currently running. They do not
 * imply that the engine or language version is a stable public release.
 */
struct BuildInfo {
    std::string_view native_architecture_version;
    std::string_view engine_version;
    std::string_view language_version;
    std::string_view compiler;
    std::string_view build_type;
    std::string_view platform;
    int cxx_standard;
};

/** Returns process-lifetime, read-only metadata for this native build. */
const BuildInfo& build_info() noexcept;

} // namespace mo2
