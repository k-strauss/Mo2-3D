#pragma once

#include <cstdint>
#include <memory>
#include <string>

#include "mo2/render/render_backend.hpp"

namespace mo2 {

// Initialisation Vulkan native sans dépendance Vulkan dans les headers publics.
// Le SDK est détecté facultativement par CMake ; sans SDK, initialize() échoue
// proprement et le reste du moteur continue de compiler.
class VulkanDevice final {
public:
    VulkanDevice();
    ~VulkanDevice();
    VulkanDevice(const VulkanDevice&) = delete;
    VulkanDevice& operator=(const VulkanDevice&) = delete;
    VulkanDevice(VulkanDevice&&) noexcept;
    VulkanDevice& operator=(VulkanDevice&&) noexcept;

    static bool sdk_available() noexcept;
    bool initialize(std::string* error = nullptr);
    void shutdown() noexcept;
    bool initialized() const noexcept;
    const std::string& device_name() const noexcept;
    std::uint32_t api_version() const noexcept;
    std::uint32_t graphics_queue_family() const noexcept;
    RenderCapabilities capabilities() const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace mo2
