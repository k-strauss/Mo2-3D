#include "mo2/plugins/plugin_security.hpp"
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <utility>
namespace mo2::plugins { namespace {
bool valid_id(const std::string& id) {
 return !id.empty() && id.size() <= 128 && std::all_of(id.begin(), id.end(), [](unsigned char c) { return std::isalnum(c) || c == '_' || c == '-' || c == '.'; });
}
bool valid_digest(const std::string& d) {
 return d.size() == 64 && std::all_of(d.begin(), d.end(), [](unsigned char c) { return std::isxdigit(c) != 0; });
}
bool is_within(const std::filesystem::path& root, const std::filesystem::path& candidate) {
 auto r = root.begin(); auto c = candidate.begin();
 for (; r != root.end(); ++r, ++c) if (c == candidate.end() || *r != *c) return false;
 return true;
}
}
PluginSecurityPolicy::PluginSecurityPolicy(PluginSecurityOptions options) : options_(std::move(options)) {}
PluginSecurityDecision PluginSecurityPolicy::evaluate(const PluginSecurityRequest& request) const {
 PluginSecurityDecision d;
 if (!valid_id(request.id)) { d.error = "Plugin id is empty or contains unsupported characters."; return d; }
 if (options_.trusted_root.empty() || request.library_path.empty()) { d.error = "A trusted plugin root and library path are required."; return d; }
 std::error_code ec;
 const auto root = std::filesystem::canonical(options_.trusted_root, ec);
 if (ec || !std::filesystem::is_directory(root, ec) || ec) { d.error = "Trusted plugin root is not an accessible directory."; return d; }
 const auto file = std::filesystem::canonical(request.library_path, ec);
 if (ec || !std::filesystem::is_regular_file(file, ec) || ec) { d.error = "Plugin library is not an accessible regular file."; return d; }
 if (!is_within(root, file)) { d.error = "Plugin library resolves outside the trusted plugin root."; return d; }
 std::set<std::string> seen;
 for (const auto& cap : request.capabilities) {
  if (cap.empty() || !seen.insert(cap).second) { d.error = "Plugin requests an empty or duplicate capability."; return d; }
  if (options_.allowed_capabilities.count(cap) == 0) { d.error = "Plugin capability is not allowed: " + cap; return d; }
 }
 if (options_.require_sha256_verification) {
  if (!valid_digest(request.sha256) || !options_.verify_sha256) { d.error = "A valid SHA-256 digest and verifier are required."; return d; }
  std::string why; bool ok = false;
  try { ok = options_.verify_sha256(file.string(), request.sha256, why); }
  catch (...) { d.error = "Plugin digest verifier raised an exception."; return d; }
  if (!ok) { d.error = why.empty() ? "Plugin SHA-256 verification failed." : why; return d; }
 }
 d.allowed = true; d.canonical_path = file.string(); return d;
}
} // namespace mo2::plugins
