#define MO2_PLUGIN_BUILD
#include "mo2/plugins/plugin_api.h"

namespace {
const Mo2PluginDescriptor descriptor{
    sizeof(Mo2PluginDescriptor), MO2_PLUGIN_API_VERSION,
    "mo2.sample.extension", "Mo2 Sample Extension", "1.0.0"
};
}

extern "C" MO2_PLUGIN_EXPORT const Mo2PluginDescriptor* mo2_plugin_query(void) {
    return &descriptor;
}

extern "C" MO2_PLUGIN_EXPORT uint8_t mo2_plugin_start(const Mo2PluginHostApi* host) {
    if (!host || host->struct_size < sizeof(Mo2PluginHostApi) ||
        host->api_version != MO2_PLUGIN_API_VERSION ||
        !host->register_component_type) return 0;
    if (host->log) host->log(host->host_context, 1, "Sample extension started.");
    return host->register_component_type(host->host_context,
        "SampleExtensionComponent", "Component registered by the sample native plugin.");
}

extern "C" MO2_PLUGIN_EXPORT void mo2_plugin_stop(void) {
}
