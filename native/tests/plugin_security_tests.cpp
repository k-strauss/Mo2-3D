#include "mo2/plugins/plugin_security.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

int main() {
    namespace fs = std::filesystem;
    using namespace mo2::plugins;

    const auto root = fs::temp_directory_path() / "mo2_plugin_security_tests";
    const auto outside = fs::temp_directory_path() / "mo2_plugin_security_outside.bin";
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root);
    {
        std::ofstream file(root / "trusted.plugin");
        file << "plugin";
    }
    {
        std::ofstream file(outside);
        file << "outside";
    }

    PluginSecurityOptions options;
    options.trusted_root = root.string();
    options.allowed_capabilities = {"log", "register_component"};
    options.verify_sha256 = [](const std::string&, const std::string& digest, std::string&) {
        return digest == std::string(64, 'a');
    };
    PluginSecurityPolicy policy(options);
    PluginSecurityRequest request{
        "sample.plugin", (root / "trusted.plugin").string(),
        std::string(64, 'a'), {"log"}
    };

    auto decision = policy.evaluate(request);
    assert(decision.allowed);
    assert(decision.canonical_path == fs::canonical(root / "trusted.plugin").string());

    request.capabilities = {"filesystem.write"};
    assert(!policy.evaluate(request).allowed);
    request.capabilities = {"log", "log"};
    assert(!policy.evaluate(request).allowed);
    request.capabilities = {""};
    assert(!policy.evaluate(request).allowed);
    request.capabilities = {"../log"};
    assert(!policy.evaluate(request).allowed);
    request.capabilities = {std::string(65, 'a')};
    assert(!policy.evaluate(request).allowed);
    request.capabilities.assign(65, "log");
    assert(!policy.evaluate(request).allowed);

    request.capabilities = {"log"};
    request.sha256 = "bad";
    assert(!policy.evaluate(request).allowed);
    request.sha256 = std::string(64, 'b');
    assert(!policy.evaluate(request).allowed);
    request.sha256 = std::string(64, 'a');
    request.library_path = outside.string();
    assert(!policy.evaluate(request).allowed);

    request.library_path = (root / "trusted.plugin").string();
    request.id = "../invalid";
    assert(!policy.evaluate(request).allowed);
    request.id = ".hidden";
    assert(!policy.evaluate(request).allowed);
    request.id = std::string(129, 'x');
    assert(!policy.evaluate(request).allowed);
    request.id = std::string("\xC3\xA9");
    assert(!policy.evaluate(request).allowed);

    request.id = "sample.plugin";
    PluginSecurityOptions throwing_options = options;
    throwing_options.verify_sha256 = [](const std::string&, const std::string&, std::string&) -> bool {
        throw std::runtime_error("test verifier failure");
    };
    assert(!PluginSecurityPolicy(throwing_options).evaluate(request).allowed);

    PluginSecurityOptions no_digest_options = options;
    no_digest_options.require_sha256_verification = false;
    no_digest_options.verify_sha256 = {};
    request.sha256.clear();
    assert(PluginSecurityPolicy(no_digest_options).evaluate(request).allowed);

    const auto link = root / "outside-link.plugin";
    fs::create_symlink(outside, link, ec);
    if (!ec) {
        request.library_path = link.string();
        assert(!policy.evaluate(request).allowed);
    }

    fs::remove_all(root, ec);
    fs::remove(outside, ec);
    std::cout << "Plugin security policy tests passed.\n";
    return 0;
}
