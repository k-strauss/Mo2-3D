#pragma once
#include "mo2/core/scene.hpp"
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace mo2::save {
inline constexpr std::uint32_t kSaveFormatVersion = 1;
struct SaveGameEntity {
    EntityId id{0};
    std::string name;
    bool active{true};
    Transform transform{};
    EntityId parent{0}; // zero means root
};
struct SaveGameData {
    std::string title;
    std::uint64_t play_time_seconds{0};
    std::vector<SaveGameEntity> entities;
};
struct SaveGameLimits {
    std::size_t max_entities{100000};
    std::size_t max_name_bytes{4096};
    std::size_t max_title_bytes{4096};
};

bool valid_save(const SaveGameData& data,
                SaveGameLimits limits = {}) noexcept;
bool capture_scene(const Scene& scene, SaveGameData& output,
                   std::string title = {},
                   std::uint64_t play_time_seconds = 0);
bool restore_scene(const SaveGameData& data, std::unique_ptr<Scene>& output,
                   SaveGameLimits limits = {});
bool save_to_file(const std::filesystem::path& path,
                  const SaveGameData& data, SaveGameLimits limits = {});
bool load_from_file(const std::filesystem::path& path,
                    SaveGameData& output, SaveGameLimits limits = {});
} // namespace mo2::save
