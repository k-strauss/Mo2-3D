#pragma once

#include <cstdint>
#include <memory>
#include <string>

#include "mo2/render/render_backend.hpp"

namespace mo2 {

// Bootstrap Direct3D 12 natif. Aucun type Windows/D3D n'est exposé dans l'API
// publique. Sur les autres plateformes, sdk_available() vaut false.
class DirectX12Device final {
public:
    DirectX12Device();
    ~DirectX12Device();
    DirectX12Device(const DirectX12Device&) = delete;
    DirectX12Device& operator=(const DirectX12Device&) = delete;
    DirectX12Device(DirectX12Device&&) noexcept;
    DirectX12Device& operator=(DirectX12Device&&) noexcept;

    static bool sdk_available() noexcept;
    bool initialize(std::string* error = nullptr);
    void shutdown() noexcept;
    bool initialized() const noexcept;
    const std::string& device_name() const noexcept;
    std::uint32_t feature_level() const noexcept;
    RenderCapabilities capabilities() const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace mo2
