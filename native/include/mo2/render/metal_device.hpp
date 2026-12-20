#pragma once
#include <memory>
#include <string>
#include "mo2/render/render_backend.hpp"
namespace mo2 {
// Initialisation native de Metal. Les types Objective-C restent privés au .mm.
class MetalDevice final {
public:
    MetalDevice();
    ~MetalDevice();
    MetalDevice(const MetalDevice&) = delete;
    MetalDevice& operator=(const MetalDevice&) = delete;
    MetalDevice(MetalDevice&&) noexcept;
    MetalDevice& operator=(MetalDevice&&) noexcept;
    static bool sdk_available() noexcept;
    bool initialize(std::string* error = nullptr);
    void shutdown() noexcept;
    bool initialized() const noexcept;
    const std::string& device_name() const noexcept;
    RenderCapabilities capabilities() const noexcept;
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
} // namespace mo2
