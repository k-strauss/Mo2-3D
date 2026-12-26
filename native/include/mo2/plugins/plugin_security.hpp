#pragma once
#include <functional>
#include <set>
#include <string>
#include <vector>
namespace mo2::plugins {
struct PluginSecurityRequest { std::string id; std::string library_path; std::string sha256; std::vector<std::string> capabilities; };
struct PluginSecurityDecision { bool allowed{false}; std::string error; std::string canonical_path; };
struct PluginSecurityOptions {
 std::string trusted_root;
 std::set<std::string> allowed_capabilities;
 bool require_sha256_verification{true};
 std::function<bool(const std::string&, const std::string&, std::string&)> verify_sha256;
};
class PluginSecurityPolicy {
public:
 explicit PluginSecurityPolicy(PluginSecurityOptions options);
 PluginSecurityDecision evaluate(const PluginSecurityRequest& request) const;
private: PluginSecurityOptions options_;
};
} // namespace mo2::plugins
