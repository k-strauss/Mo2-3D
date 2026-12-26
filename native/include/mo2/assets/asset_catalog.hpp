#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace mo2::assets {

using AssetId = std::uint64_t;

struct AssetRecord {
    AssetId id{0};
    std::string source_path;
    std::string type;
    std::vector<AssetId> dependencies;
    std::uint64_t revision{1};
};

struct AssetCatalogLimits {
    std::size_t max_assets{100000};
    std::size_t max_path_bytes{1024};
    std::size_t max_type_bytes{64};
    std::size_t max_dependencies{4096};
};

/**
 * Deterministic source-asset catalog with an explicit dependency graph.
 * Paths are project-relative identifiers, not filesystem access requests.
 */
class AssetCatalog {
public:
    explicit AssetCatalog(AssetCatalogLimits limits = {});

    AssetId register_asset(std::string_view source_path, std::string_view type);
    bool unregister_asset(AssetId id);
    bool set_dependencies(AssetId id, std::vector<AssetId> dependencies);

    const AssetRecord* find(AssetId id) const noexcept;
    const AssetRecord* find(std::string_view source_path) const noexcept;
    std::vector<AssetRecord> assets() const;
    std::vector<AssetId> import_order(AssetId root) const;
    std::size_t size() const noexcept;
    const AssetCatalogLimits& limits() const noexcept;

    static bool valid_source_path(std::string_view path,
                                  std::size_t max_bytes = 1024) noexcept;
    static AssetId stable_id(std::string_view normalized_path) noexcept;

private:
    bool reaches(AssetId from, AssetId target,
                 std::vector<AssetId>& visited) const;

    AssetCatalogLimits limits_;
    std::unordered_map<AssetId, AssetRecord> records_;
    std::unordered_map<std::string, AssetId> by_path_;
};

} // namespace mo2::assets
