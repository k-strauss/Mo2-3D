#pragma once
#include <cstddef>
#include <filesystem>
#include <functional>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <typeindex>
#include <unordered_map>
#include <utility>
namespace mo2 {
struct ResourceCacheStats { std::size_t hits{0}, misses{0}, loads{0}, unloads{0}, entries{0}; };
/** Thread-safe, type-aware cache. Loaders run under the mutex to prevent duplicate concurrent loads; do not call this manager recursively from a loader. */
class ResourceManager {
public:
    ResourceManager() = default;
    ResourceManager(const ResourceManager&) = delete;
    ResourceManager& operator=(const ResourceManager&) = delete;
    template<class T, class Loader>
    std::shared_ptr<T> load(const std::filesystem::path& path, Loader&& loader) {
        const Key key{normalize(path), std::type_index(typeid(T))};
        if (key.path.empty()) throw std::invalid_argument("resource path must not be empty");
        std::lock_guard<std::mutex> lock(mutex_);
        const auto found = resources_.find(key);
        if (found != resources_.end()) { ++stats_.hits; return std::static_pointer_cast<T>(found->second); }
        ++stats_.misses;
        auto resource = std::make_shared<T>(std::invoke(std::forward<Loader>(loader)));
        resources_.emplace(key, resource);
        ++stats_.loads; stats_.entries = resources_.size();
        return resource;
    }
    template<class T>
    std::shared_ptr<T> get(const std::filesystem::path& path) const {
        const Key key{normalize(path), std::type_index(typeid(T))};
        if (key.path.empty()) return {};
        std::lock_guard<std::mutex> lock(mutex_);
        const auto found = resources_.find(key);
        return found == resources_.end() ? std::shared_ptr<T>{} : std::static_pointer_cast<T>(found->second);
    }
    template<class T>
    bool unload(const std::filesystem::path& path) {
        const Key key{normalize(path), std::type_index(typeid(T))};
        if (key.path.empty()) return false;
        std::lock_guard<std::mutex> lock(mutex_);
        if (resources_.erase(key) == 0) return false;
        ++stats_.unloads; stats_.entries = resources_.size(); return true;
    }
    void clear() noexcept {
        std::lock_guard<std::mutex> lock(mutex_);
        stats_.unloads += resources_.size(); resources_.clear(); stats_.entries = 0;
    }
    bool contains(const std::filesystem::path& path) const {
        const auto normalized = normalize(path);
        if (normalized.empty()) return false;
        std::lock_guard<std::mutex> lock(mutex_);
        for (const auto& entry : resources_) if (entry.first.path == normalized) return true;
        return false;
    }
    std::size_t size() const noexcept { std::lock_guard<std::mutex> lock(mutex_); return resources_.size(); }
    ResourceCacheStats stats() const noexcept {
        std::lock_guard<std::mutex> lock(mutex_); auto result=stats_; result.entries=resources_.size(); return result;
    }
    static std::string normalize(const std::filesystem::path& path) {
        if (path.empty()) return {};
        std::error_code error; auto absolute=std::filesystem::absolute(path,error);
        return (error ? path : absolute).lexically_normal().generic_string();
    }
private:
    struct Key {
        std::string path; std::type_index type{typeid(void)};
        bool operator==(const Key& other) const noexcept { return path==other.path && type==other.type; }
    };
    struct KeyHash {
        std::size_t operator()(const Key& key) const noexcept {
            const auto h=std::hash<std::string>{}(key.path), t=key.type.hash_code();
            return h ^ (t + 0x9e3779b9U + (h<<6U) + (h>>2U));
        }
    };
    mutable std::mutex mutex_;
    std::unordered_map<Key,std::shared_ptr<void>,KeyHash> resources_;
    ResourceCacheStats stats_{};
};
} // namespace mo2
