#include "mo2/plugins/plugin_security.hpp"

#include <algorithm>
#include <filesystem>
#include <utility>

namespace mo2::plugins {
namespace {
constexpr std::size_t kMaximumPluginIdLength = 128;
constexpr std::size_t kMaximumCapabilityLength = 64;
constexpr std::size_t kMaximumCapabilities = 64;

bool ascii_alphanumeric(unsigned char c) noexcept {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9');
}

bool valid_id(const std::string& id) {
    if (id.empty() || id.size() > kMaximumPluginIdLength ||
        !ascii_alphanumeric(static_cast<unsigned char>(id.front()))) {
        return false;
    }
    return std::all_of(id.begin(), id.end(), [](unsigned char c) {
        return ascii_alphanumeric(c) || c == '_' || c == '-' || c == '.';
    });
}

bool valid_capability(const std::string& capability) {
    if (capability.empty() || capability.size() > kMaximumCapabilityLength ||
        !ascii_alphanumeric(static_cast<unsigned char>(capability.front()))) {
        return false;
    }
    return std::all_of(capability.begin(), capability.end(), [](unsigned char c) {
        return ascii_alphanumeric(c) || c == '_' || c == '-' || c == '.';
    });
}

bool valid_digest(const std::string& digest) {
    return digest.size() == 64 &&
        std::all_of(digest.begin(), digest.end(), [](unsigned char c) {
            return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') ||
                   (c >= 'A' && c <= 'F');
        });
}

bool is_within(const std::filesystem::path& root,
               const std::filesystem::path& candidate) {
    auto root_part = root.begin();
    auto candidate_part = candidate.begin();
    for (; root_part != root.end(); ++root_part, ++candidate_part) {
        if (candidate_part == candidate.end() || *root_part != *candidate_part) {
            return false;
        }
    }
    return true;
}
} // namespace

PluginSecurityPolicy::PluginSecurityPolicy(PluginSecurityOptions options)
    : options_(std::move(options)) {}

PluginSecurityDecision PluginSecurityPolicy::evaluate(
    const PluginSecurityRequest& request) const {
    PluginSecurityDecision decision;
    if (!valid_id(request.id)) {
        decision.error = "Plugin id is empty, too long, or contains unsupported characters.";
        return decision;
    }
    if (options_.trusted_root.empty() || request.library_path.empty()) {
        decision.error = "A trusted plugin root and library path are required.";
        return decision;
    }
    if (request.capabilities.size() > kMaximumCapabilities) {
        decision.error = "Plugin requests too many capabilities.";
        return decision;
    }

    std::error_code ec;
    const auto root = std::filesystem::canonical(options_.trusted_root, ec);
    if (ec || !std::filesystem::is_directory(root, ec) || ec) {
        decision.error = "Trusted plugin root is not an accessible directory.";
        return decision;
    }
    const auto file = std::filesystem::canonical(request.library_path, ec);
    if (ec || !std::filesystem::is_regular_file(file, ec) || ec) {
        decision.error = "Plugin library is not an accessible regular file.";
        return decision;
    }
    if (!is_within(root, file)) {
        decision.error = "Plugin library resolves outside the trusted plugin root.";
        return decision;
    }

    std::set<std::string> seen;
    for (const auto& capability : request.capabilities) {
        if (!valid_capability(capability)) {
            decision.error = "Plugin capability is empty, too long, or malformed.";
            return decision;
        }
        if (!seen.insert(capability).second) {
            decision.error = "Plugin requests a duplicate capability.";
            return decision;
        }
        if (options_.allowed_capabilities.count(capability) == 0) {
            decision.error = "Plugin capability is not allowed: " + capability;
            return decision;
        }
    }

    if (options_.require_sha256_verification) {
        if (!valid_digest(request.sha256) || !options_.verify_sha256) {
            decision.error = "A valid SHA-256 digest and verifier are required.";
            return decision;
        }
        std::string reason;
        bool verified = false;
        try {
            verified = options_.verify_sha256(file.string(), request.sha256, reason);
        } catch (...) {
            decision.error = "Plugin digest verifier raised an exception.";
            return decision;
        }
        if (!verified) {
            decision.error = reason.empty() ? "Plugin SHA-256 verification failed." : reason;
            return decision;
        }
    }

    decision.allowed = true;
    decision.canonical_path = file.string();
    return decision;
}
} // namespace mo2::plugins
