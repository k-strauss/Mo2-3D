#include "mo2/plugins/plugin_security.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
int main() {
 namespace fs = std::filesystem; using namespace mo2::plugins;
 const auto root=fs::temp_directory_path()/"mo2_plugin_security_tests";
 const auto outside=fs::temp_directory_path()/"mo2_plugin_security_outside.bin";
 std::error_code ec; fs::remove_all(root,ec); fs::create_directories(root);
 { std::ofstream f(root/"trusted.plugin"); f<<"plugin"; } { std::ofstream f(outside); f<<"outside"; }
 PluginSecurityOptions o; o.trusted_root=root.string(); o.allowed_capabilities={"log","register_component"};
 o.verify_sha256=[](const std::string&,const std::string& digest,std::string&){return digest==std::string(64,'a');};
 PluginSecurityPolicy policy(o);
 PluginSecurityRequest q{"sample.plugin",(root/"trusted.plugin").string(),std::string(64,'a'),{"log"}};
 auto d=policy.evaluate(q); assert(d.allowed); assert(d.canonical_path==fs::canonical(root/"trusted.plugin").string());
 q.capabilities={"filesystem.write"}; assert(!policy.evaluate(q).allowed);
 q.capabilities={"log","log"}; assert(!policy.evaluate(q).allowed);
 q.capabilities={"log"}; q.sha256="bad"; assert(!policy.evaluate(q).allowed);
 q.sha256=std::string(64,'b'); assert(!policy.evaluate(q).allowed);
 q.sha256=std::string(64,'a'); q.library_path=outside.string(); assert(!policy.evaluate(q).allowed);
 q.id="../invalid"; assert(!policy.evaluate(q).allowed);
 fs::remove_all(root,ec); fs::remove(outside,ec); std::cout<<"Plugin security policy tests passed.\n";
}
