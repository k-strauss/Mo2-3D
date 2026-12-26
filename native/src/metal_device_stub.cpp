#include "mo2/render/metal_device.hpp"

#include <utility>

namespace mo2 {
struct MetalDevice::Impl {
    std::string name;
    RenderCapabilities caps{};
    bool ready{false};
};

MetalDevice::MetalDevice() : impl_(std::make_unique<Impl>()) {}
MetalDevice::~MetalDevice() = default;
MetalDevice::MetalDevice(MetalDevice&&) noexcept = default;
MetalDevice& MetalDevice::operator=(MetalDevice&&) noexcept = default;

bool MetalDevice::sdk_available() noexcept { return false; }
bool MetalDevice::initialize(std::string* error) {
    shutdown();
    if (error) *error = "Metal is available only on Apple platforms.";
    return false;
}
void MetalDevice::shutdown() noexcept {
    if (!impl_) return;
    impl_->ready = false;
    impl_->name.clear();
    impl_->caps = {};
}
bool MetalDevice::initialized() const noexcept { return impl_ && impl_->ready; }
const std::string& MetalDevice::device_name() const noexcept {
    static const std::string empty;
    return impl_ ? impl_->name : empty;
}
RenderCapabilities MetalDevice::capabilities() const noexcept {
    return impl_ ? impl_->caps : RenderCapabilities{};
}
} // namespace mo2
