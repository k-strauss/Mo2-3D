#pragma once

#include "mo2/plugins/plugin_api.h"

#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

namespace mo2::plugins {

struct ComponentTypeInfo {
    std::string name;
    std::string description;
    std::string plugin_id;
};

struct PluginInfo {
    std::string id;
    std::string name;
    std::string version;
    std::string path;
};

class PluginManager {
public:
    using LogFunction = std::function<void(int, const std::string&)>;

    explicit PluginManager(LogFunction logger = {});
    ~PluginManager();

    PluginManager(const PluginManager&) = delete;
    PluginManager& operator=(const PluginManager&) = delete;

    bool load(const std::string& library_path, std::string& error);
    bool unload(const std::string& plugin_id, std::string& error);
    void unload_all() noexcept;

    std::vector<PluginInfo> loaded_plugins() const;
    std::vector<std::string> component_types() const;
    std::vector<ComponentTypeInfo> registered_components() const;

private:
    struct LoadedPlugin {
        PluginInfo info;
        void* library{nullptr};
        Mo2PluginStopFn stop{nullptr};
    };

    static void host_log(void* context, int32_t level, const char* message) noexcept;
    static uint8_t host_register_component(void* context, const char* name,
                                           const char* description) noexcept;
    bool register_component(const char* name, const char* description);
    void remove_components(const std::string& owner) noexcept;
    void log(int level, const std::string& message) noexcept;

    LogFunction logger_;
    std::vector<LoadedPlugin> plugins_;
    std::unordered_map<std::string, ComponentTypeInfo> component_types_;
    std::string loading_plugin_id_;
};

} // namespace mo2::plugins
