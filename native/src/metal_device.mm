#include "mo2/render/metal_device.hpp"
#include <utility>
#if defined(__APPLE__) && defined(MO2_HAS_METAL)
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#endif
namespace mo2 {
struct MetalDevice::Impl {
    std::string name;
    RenderCapabilities caps{};
    bool ready{false};
#if defined(__APPLE__) && defined(MO2_HAS_METAL)
    id<MTLDevice> device = nil;
    id<MTLCommandQueue> queue = nil;
#endif
};
MetalDevice::MetalDevice() : impl_(std::make_unique<Impl>()) {}
MetalDevice::~MetalDevice() { shutdown(); }
MetalDevice::MetalDevice(MetalDevice&&) noexcept = default;
MetalDevice& MetalDevice::operator=(MetalDevice&& other) noexcept {
    if (this != &other) { shutdown(); impl_ = std::move(other.impl_); }
    return *this;
}
bool MetalDevice::sdk_available() noexcept {
#if defined(__APPLE__) && defined(MO2_HAS_METAL)
    return true;
#else
    return false;
#endif
}
bool MetalDevice::initialize(std::string* error) {
    if (!impl_) impl_ = std::make_unique<Impl>();
    shutdown();
#if defined(__APPLE__) && defined(MO2_HAS_METAL)
    @autoreleasepool {
        id<MTLDevice> device = MTLCreateSystemDefaultDevice();
        if (device == nil) {
            if (error) *error = "Aucun périphérique Metal compatible n'a été trouvé.";
            return false;
        }
        id<MTLCommandQueue> queue = [device newCommandQueue];
        if (queue == nil) {
            if (error) *error = "Impossible de créer la file de commandes Metal.";
            return false;
        }
        impl_->device = device;
        impl_->queue = queue;
        const char* name = [[device name] UTF8String];
        impl_->name = name ? name : "Metal GPU";
        impl_->caps.supports_compute = true;
        // Metal does not expose a portable max-2D-texture query on every SDK target.\n        impl_->caps.max_texture_size = 0;
        impl_->caps.max_color_attachments = 8;
        impl_->ready = true;
        return true;
    }
#else
    if (error) *error = "Metal est disponible uniquement sur macOS avec le SDK Apple.";
    return false;
#endif
}
void MetalDevice::shutdown() noexcept {
    if (!impl_) return;
#if defined(__APPLE__) && defined(MO2_HAS_METAL)
    impl_->queue = nil;
    impl_->device = nil;
#endif
    impl_->ready = false;
    impl_->name.clear();
    impl_->caps = {};
}
bool MetalDevice::initialized() const noexcept { return impl_ && impl_->ready; }
const std::string& MetalDevice::device_name() const noexcept {
    static const std::string empty;
    return impl_ ? impl_->name : empty;
}
RenderCapabilities MetalDevice::capabilities() const noexcept { return impl_ ? impl_->caps : RenderCapabilities{}; }
} // namespace mo2
