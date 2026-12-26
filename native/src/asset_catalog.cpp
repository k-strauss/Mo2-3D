#include "mo2/assets/asset_catalog.hpp"

#include <algorithm>
#include <cctype>
#include <functional>
#include <limits>
#include <utility>

namespace mo2::assets {
namespace {
std::string normalize_path(std::string_view path) {
    std::string result(path);
    std::replace(result.begin(), result.end(), '\\', '/');
    while (result.find("//") != std::string::npos)
        result.replace(result.find("//"), 2, "/");
    return result;
}
}

AssetCatalog::AssetCatalog(AssetCatalogLimits limits) : limits_(limits) {
    if (limits_.max_assets == 0) limits_.max_assets = 1;
    if (limits_.max_path_bytes == 0) limits_.max_path_bytes = 1;
    if (limits_.max_type_bytes == 0) limits_.max_type_bytes = 1;
    if (limits_.max_dependencies == 0) limits_.max_dependencies = 1;
}

bool AssetCatalog::valid_source_path(std::string_view path,
                                     std::size_t max_bytes) noexcept {
    if (path.empty() || path.size() > max_bytes || path.front() == '/' ||
        path.front() == '\\' || path.find(':') != std::string_view::npos ||
        path.find('\\') != std::string_view::npos) return false;
    std::size_t start = 0;
    while (start <= path.size()) {
        const auto end = path.find('/', start);
        const auto part = path.substr(start, end == std::string_view::npos
            ? path.size() - start : end - start);
        if (part.empty() || part == "." || part == "..") return false;
        if (end == std::string_view::npos) break;
        start = end + 1;
    }
    return true;
}

AssetId AssetCatalog::stable_id(std::string_view path) noexcept {
    // 64-bit FNV-1a. The path must already be normalized and project-relative.
    std::uint64_t hash = 14695981039346656037ULL;
    for (const unsigned char byte : path) {
        hash ^= byte;
        hash *= 1099511628211ULL;
    }
    return hash == 0 ? 1 : hash;
}

AssetId AssetCatalog::register_asset(std::string_view source_path,
                                     std::string_view type) {
    if (!valid_source_path(source_path, limits_.max_path_bytes) ||
        type.empty() || type.size() > limits_.max_type_bytes) return 0;
    for (const unsigned char c : type)
        if (!(std::isalnum(c) || c == '_' || c == '-' || c == '.')) return 0;

    const auto path = normalize_path(source_path);
    const auto existing = by_path_.find(path);
    if (existing != by_path_.end()) {
        const auto* record = find(existing->second);
        return record && record->type == type ? existing->second : 0;
    }
    if (records_.size() >= limits_.max_assets) return 0;

    const auto id = stable_id(path);
    const auto collision = records_.find(id);
    if (collision != records_.end()) {
        // Never silently alias two different project-relative source paths.
        return collision->second.source_path == path ? id : 0;
    }
    AssetRecord record;
    record.id = id;
    record.source_path = path;
    record.type = std::string(type);
    records_.emplace(id, std::move(record));
    by_path_.emplace(path, id);
    return id;
}

bool AssetCatalog::reaches(AssetId from, AssetId target,
                           std::vector<AssetId>& visited) const {
    if (from == target) return true;
    if (std::find(visited.begin(), visited.end(), from) != visited.end())
        return false;
    visited.push_back(from);
    const auto* record = find(from);
    if (!record) return false;
    for (const auto dependency : record->dependencies)
        if (reaches(dependency, target, visited)) return true;
    return false;
}

bool AssetCatalog::set_dependencies(AssetId id,
                                    std::vector<AssetId> dependencies) {
    auto found = records_.find(id);
    if (found == records_.end() || dependencies.size() > limits_.max_dependencies)
        return false;
    std::sort(dependencies.begin(), dependencies.end());
    dependencies.erase(std::unique(dependencies.begin(), dependencies.end()),
                       dependencies.end());
    for (const auto dependency : dependencies) {
        if (dependency == id || records_.find(dependency) == records_.end())
            return false;
        std::vector<AssetId> visited;
        if (reaches(dependency, id, visited)) return false;
    }
    if (found->second.dependencies != dependencies) {
        found->second.dependencies = std::move(dependencies);
        ++found->second.revision;
    }
    return true;
}

bool AssetCatalog::unregister_asset(AssetId id) {
    const auto found = records_.find(id);
    if (found == records_.end()) return false;
    for (const auto& entry : records_)
        if (std::find(entry.second.dependencies.begin(),
                      entry.second.dependencies.end(), id) !=
            entry.second.dependencies.end()) return false;
    by_path_.erase(found->second.source_path);
    records_.erase(found);
    return true;
}

const AssetRecord* AssetCatalog::find(AssetId id) const noexcept {
    const auto found = records_.find(id);
    return found == records_.end() ? nullptr : &found->second;
}

const AssetRecord* AssetCatalog::find(std::string_view source_path) const noexcept {
    if (!valid_source_path(source_path, limits_.max_path_bytes)) return nullptr;
    const auto found = by_path_.find(normalize_path(source_path));
    return found == by_path_.end() ? nullptr : find(found->second);
}

std::vector<AssetRecord> AssetCatalog::assets() const {
    std::vector<AssetRecord> result;
    result.reserve(records_.size());
    for (const auto& entry : records_) result.push_back(entry.second);
    std::sort(result.begin(), result.end(),
        [](const AssetRecord& a, const AssetRecord& b) { return a.id < b.id; });
    return result;
}

std::vector<AssetId> AssetCatalog::import_order(AssetId root) const {
    if (!find(root)) return {};
    std::vector<AssetId> order;
    std::vector<AssetId> visited;
    std::function<void(AssetId)> visit = [&](AssetId id) {
        if (std::find(visited.begin(), visited.end(), id) != visited.end()) return;
        visited.push_back(id);
        const auto* record = find(id);
        if (!record) return;
        for (const auto dependency : record->dependencies) visit(dependency);
        order.push_back(id);
    };
    visit(root);
    return order;
}

std::size_t AssetCatalog::size() const noexcept { return records_.size(); }
const AssetCatalogLimits& AssetCatalog::limits() const noexcept { return limits_; }

} // namespace mo2::assets
