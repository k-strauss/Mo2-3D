#pragma once

#include <stdint.h>

#if defined(_WIN32)
  #if defined(MO2_PLUGIN_BUILD)
    #define MO2_PLUGIN_EXPORT __declspec(dllexport)
  #else
    #define MO2_PLUGIN_EXPORT __declspec(dllimport)
  #endif
#else
  #define MO2_PLUGIN_EXPORT __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define MO2_PLUGIN_API_VERSION 1u

typedef struct Mo2PluginHostApi {
    uint32_t struct_size;
    uint32_t api_version;
    void* host_context;
    void (*log)(void* host_context, int32_t level, const char* message);
    uint8_t (*register_component_type)(void* host_context, const char* name, const char* description);
} Mo2PluginHostApi;

typedef struct Mo2PluginDescriptor {
    uint32_t struct_size;
    uint32_t api_version;
    const char* id;
    const char* name;
    const char* version;
} Mo2PluginDescriptor;

typedef const Mo2PluginDescriptor* (*Mo2PluginQueryFn)(void);
typedef uint8_t (*Mo2PluginStartFn)(const Mo2PluginHostApi* host);
typedef void (*Mo2PluginStopFn)(void);

MO2_PLUGIN_EXPORT const Mo2PluginDescriptor* mo2_plugin_query(void);
MO2_PLUGIN_EXPORT uint8_t mo2_plugin_start(const Mo2PluginHostApi* host);
MO2_PLUGIN_EXPORT void mo2_plugin_stop(void);

#ifdef __cplusplus
}
#endif
