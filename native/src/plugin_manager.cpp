#include "mo2/plugins/plugin_manager.hpp"

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <utility>

#if defined(_WIN32)
  #define NOMINMAX
  #include <windows.h>
#else
  #include <dlfcn.h>
#endif

namespace mo2::plugins {
namespace {

void* open_library(const std::string& path) noexcept {
#if defined(_WIN32)
    return reinterpret_cast<void*>(LoadLibraryA(path.c_str()));
#else
    return dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
#endif
}

void close_library(void* library) noexcept {
    if (!library) return;
#if defined(_WIN32)
    FreeLibrary(reinterpret_cast<HMODULE>(library));
#else
    dlclose(library);
#endif
}

void* find_symbol(void* library, const char* name) noexcept {
#if defined(_WIN32)
    return reinterpret_cast<void*>(GetProcAddress(reinterpret_cast<HMODULE>(library), name));
#else
    return dlsym(library, name);
#endif
}

bool valid_text(const char* value) noexcept {
    return value != nullptr && value[0] != '\0';
}

} // namespace

PluginManager::PluginManager(LogFunction logger) : logger_(std::move(logger)) {}

PluginManager::~PluginManager() {
    unload_all();
}

bool PluginManager::load(const std::string& library_path, std::string& error) {
    error.clear();
    if (library_path.empty()) {
        error = "Plugin path is empty.";
        return false;
    }

    const auto path = std::filesystem::path(library_path);
    if (!std::filesystem::is_regular_file(path)) {
        error = "Plugin library does not exist: " + library_path;
        return false;
    }

    const std::string absolute_path = std::filesystem::absolute(path).string();
    void* library = open_library(absolute_path);
    if (!library) {
        error = "Unable to load plugin library: " + library_path;
        return false;
    }

    const auto query = reinterpret_cast<Mo2PluginQueryFn>(find_symbol(library, "mo2_plugin_query"));
    const auto start = reinterpret_cast<Mo2PluginStartFn>(find_symbol(library, "mo2_plugin_start"));
    const auto stop = reinterpret_cast<Mo2PluginStopFn>(find_symbol(library, "mo2_plugin_stop"));
    if (!query || !start || !stop) {
        error = "Plugin is missing one or more required ABI entry points.";
        close_library(library);
        return false;
    }

    const Mo2PluginDescriptor* descriptor = nullptr;
    try {
        descriptor = query();
    } catch (...) {
        error = "Plugin query callback threw an exception.";
        close_library(library);
        return false;
    }
    if (!descriptor || descriptor->struct_size < sizeof(Mo2PluginDescriptor) ||
        descriptor->api_version != MO2_PLUGIN_API_VERSION ||
        !valid_text(descriptor->id) || !valid_text(descriptor->name) ||
        !valid_text(descriptor->version)) {
        error = "Plugin descriptor is invalid or uses an unsupported API version.";
        close_library(library);
        return false;
    }

    const std::string id(descriptor->id);
    if (std::any_of(plugins_.begin(), plugins_.end(),
        [&id](const LoadedPlugin& item) { return item.info.id == id; })) {
        error = "A plugin with this id is already loaded: " + id;
        close_library(library);
        return false;
    }

    PluginInfo info{id, descriptor->name, descriptor->version, absolute_path};
    loading_plugin_id_ = id;
    const Mo2PluginHostApi host{
        sizeof(Mo2PluginHostApi), MO2_PLUGIN_API_VERSION, this,
        &PluginManager::host_log, &PluginManager::host_register_component
    };
    bool started = false;
    try {
        started = start(&host) != 0;
    } catch (...) {
        error = "Plugin start callback threw an exception: " + id;
    }
    loading_plugin_id_.clear();

    if (!started) {
        remove_components(id);
        if (error.empty()) error = "Plugin start callback returned failure: " + id;
        close_library(library);
        return false;
    }

    plugins_.push_back(LoadedPlugin{std::move(info), library, stop});
    log(1, "Loaded plugin: " + id);
    return true;
}

bool PluginManager::unload(const std::string& plugin_id, std::string& error) {
    error.clear();
    const auto found = std::find_if(plugins_.begin(), plugins_.end(),
        [&plugin_id](const LoadedPlugin& item) { return item.info.id == plugin_id; });
    if (found == plugins_.end()) {
        error = "Plugin is not loaded: " + plugin_id;
        return false;
    }

    if (found->stop) {
        try { found->stop(); }
        catch (...) { log(2, "Plugin stop callback threw an exception: " + plugin_id); }
    }
    remove_components(plugin_id);
    close_library(found->library);
    log(1, "Unloaded plugin: " + plugin_id);
    plugins_.erase(found);
    return true;
}

void PluginManager::unload_all() noexcept {
    while (!plugins_.empty()) {
        const std::string id = plugins_.back().info.id;
        std::string ignored;
        unload(id, ignored);
    }
}

std::vector<PluginInfo> PluginManager::loaded_plugins() const {
    std::vector<PluginInfo> result;
    result.reserve(plugins_.size());
    for (const auto& plugin : plugins_) result.push_back(plugin.info);
    return result;
}

std::vector<std::string> PluginManager::component_types() const {
    std::vector<std::string> result;
    result.reserve(component_types_.size());
    for (const auto& item : component_types_) result.push_back(item.first);
    std::sort(result.begin(), result.end());
    return result;
}

std::vector<ComponentTypeInfo> PluginManager::registered_components() const {
    std::vector<ComponentTypeInfo> result;
    result.reserve(component_types_.size());
    for (const auto& item : component_types_) result.push_back(item.second);
    std::sort(result.begin(), result.end(),
        [](const ComponentTypeInfo& a, const ComponentTypeInfo& b) { return a.name < b.name; });
    return result;
}

void PluginManager::host_log(void* context, int32_t level, const char* message) noexcept {
    if (!context) return;
    auto* manager = static_cast<PluginManager*>(context);
    manager->log(level, message ? message : "");
}

uint8_t PluginManager::host_register_component(void* context, const char* name,
                                               const char* description) noexcept {
    if (!context) return 0;
    auto* manager = static_cast<PluginManager*>(context);
    try {
        return manager->register_component(name, description) ? 1 : 0;
    } catch (...) {
        return 0;
    }
}

bool PluginManager::register_component(const char* name, const char* description) {
    if (loading_plugin_id_.empty() || !valid_text(name) || !valid_text(description)) return false;
    const std::string key(name);
    return component_types_.emplace(key, ComponentTypeInfo{key, description, loading_plugin_id_}).second;
}

void PluginManager::remove_components(const std::string& owner) noexcept {
    for (auto item = component_types_.begin(); item != component_types_.end();) {
        if (item->second.plugin_id == owner) item = component_types_.erase(item);
        else ++item;
    }
}

void PluginManager::log(int level, const std::string& message) noexcept {
    if (!logger_) return;
    try { logger_(level, message); } catch (...) {}
}

} // namespace mo2::plugins
