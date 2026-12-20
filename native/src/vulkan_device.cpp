#include "mo2/render/vulkan_device.hpp"

#include <utility>
#include <vector>

#if defined(MO2_HAS_VULKAN)
#include <vulkan/vulkan.h>
#endif

namespace mo2 {

struct VulkanDevice::Impl {
    std::string name;
    std::uint32_t version{0};
    std::uint32_t graphics_family{0};
    RenderCapabilities caps{};
    bool ready{false};
#if defined(MO2_HAS_VULKAN)
    VkInstance instance{VK_NULL_HANDLE};
    VkPhysicalDevice physical{VK_NULL_HANDLE};
    VkDevice device{VK_NULL_HANDLE};
    VkQueue graphics_queue{VK_NULL_HANDLE};
#endif
};

VulkanDevice::VulkanDevice() : impl_(std::make_unique<Impl>()) {}
VulkanDevice::~VulkanDevice() { shutdown(); }
VulkanDevice::VulkanDevice(VulkanDevice&&) noexcept = default;
VulkanDevice& VulkanDevice::operator=(VulkanDevice&& other) noexcept {
    if (this != &other) {
        shutdown();
        impl_ = std::move(other.impl_);
    }
    return *this;
}

bool VulkanDevice::sdk_available() noexcept {
#if defined(MO2_HAS_VULKAN)
    return true;
#else
    return false;
#endif
}

bool VulkanDevice::initialize(std::string* error) {
    if (!impl_) impl_ = std::make_unique<Impl>();
    shutdown();
#if defined(MO2_HAS_VULKAN)
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.pApplicationName = "Mo2-3D";
    app.applicationVersion = VK_MAKE_API_VERSION(0, 3, 0, 0);
    app.pEngineName = "Mo2-3D Engine";
    app.engineVersion = VK_MAKE_API_VERSION(0, 2, 0, 0);
    app.apiVersion = VK_API_VERSION_1_0;

    VkInstanceCreateInfo instance_info{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    instance_info.pApplicationInfo = &app;
    VkResult result = vkCreateInstance(&instance_info, nullptr, &impl_->instance);
    if (result != VK_SUCCESS) {
        if (error) *error = "vkCreateInstance a échoué (code " + std::to_string(result) + ").";
        shutdown();
        return false;
    }

    std::uint32_t count = 0;
    result = vkEnumeratePhysicalDevices(impl_->instance, &count, nullptr);
    if (result != VK_SUCCESS || count == 0) {
        if (error) *error = "Aucun périphérique physique Vulkan disponible.";
        shutdown();
        return false;
    }
    std::vector<VkPhysicalDevice> devices(count);
    result = vkEnumeratePhysicalDevices(impl_->instance, &count, devices.data());
    if (result != VK_SUCCESS) {
        if (error) *error = "Échec de l'énumération des périphériques Vulkan.";
        shutdown();
        return false;
    }

    int best_score = -1;
    for (const auto candidate : devices) {
        VkPhysicalDeviceProperties properties{};
        vkGetPhysicalDeviceProperties(candidate, &properties);
        std::uint32_t family_count = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(candidate, &family_count, nullptr);
        std::vector<VkQueueFamilyProperties> families(family_count);
        vkGetPhysicalDeviceQueueFamilyProperties(candidate, &family_count, families.data());
        for (std::uint32_t i = 0; i < family_count; ++i) {
            if ((families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) == 0 || families[i].queueCount == 0) continue;
            const int score = properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 2 : 1;
            if (score > best_score) {
                best_score = score;
                impl_->physical = candidate;
                impl_->graphics_family = i;
                impl_->name = properties.deviceName;
                impl_->version = properties.apiVersion;
                VkPhysicalDeviceProperties limits{};
                vkGetPhysicalDeviceProperties(candidate, &limits);
                impl_->caps.max_texture_size = limits.limits.maxImageDimension2D;
                impl_->caps.max_color_attachments = limits.limits.maxColorAttachments;
                impl_->caps.supports_compute = (families[i].queueFlags & VK_QUEUE_COMPUTE_BIT) != 0;
            }
        }
    }
    if (impl_->physical == VK_NULL_HANDLE) {
        if (error) *error = "Aucun périphérique Vulkan avec une file graphique n'a été trouvé.";
        shutdown();
        return false;
    }

    const float priority = 1.0F;
    VkDeviceQueueCreateInfo queue_info{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    queue_info.queueFamilyIndex = impl_->graphics_family;
    queue_info.queueCount = 1;
    queue_info.pQueuePriorities = &priority;
    VkPhysicalDeviceFeatures enabled_features{};
    VkDeviceCreateInfo device_info{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    device_info.queueCreateInfoCount = 1;
    device_info.pQueueCreateInfos = &queue_info;
    device_info.pEnabledFeatures = &enabled_features;
    result = vkCreateDevice(impl_->physical, &device_info, nullptr, &impl_->device);
    if (result != VK_SUCCESS) {
        if (error) *error = "vkCreateDevice a échoué (code " + std::to_string(result) + ").";
        shutdown();
        return false;
    }
    vkGetDeviceQueue(impl_->device, impl_->graphics_family, 0, &impl_->graphics_queue);
    impl_->ready = impl_->graphics_queue != VK_NULL_HANDLE;
    if (!impl_->ready) {
        if (error) *error = "La file graphique Vulkan n'a pas pu être récupérée.";
        shutdown();
        return false;
    }
    return true;
#else
    if (error) *error = "Le SDK Vulkan n'a pas été trouvé à la configuration CMake (Vulkan::Vulkan).";
    return false;
#endif
}

void VulkanDevice::shutdown() noexcept {
#if defined(MO2_HAS_VULKAN)
    if (!impl_) return;
    if (impl_->device != VK_NULL_HANDLE) {
        vkDeviceWaitIdle(impl_->device);
        vkDestroyDevice(impl_->device, nullptr);
    }
    if (impl_->instance != VK_NULL_HANDLE) vkDestroyInstance(impl_->instance, nullptr);
    impl_->device = VK_NULL_HANDLE;
    impl_->physical = VK_NULL_HANDLE;
    impl_->graphics_queue = VK_NULL_HANDLE;
    impl_->instance = VK_NULL_HANDLE;
#endif
    if (impl_) {
        impl_->ready = false;
        impl_->name.clear();
        impl_->version = 0;
        impl_->graphics_family = 0;
        impl_->caps = {};
    }
}

bool VulkanDevice::initialized() const noexcept { return impl_ && impl_->ready; }
const std::string& VulkanDevice::device_name() const noexcept {
    static const std::string empty;
    return impl_ ? impl_->name : empty;
}
std::uint32_t VulkanDevice::api_version() const noexcept { return impl_ ? impl_->version : 0; }
std::uint32_t VulkanDevice::graphics_queue_family() const noexcept { return impl_ ? impl_->graphics_family : 0; }
RenderCapabilities VulkanDevice::capabilities() const noexcept { return impl_ ? impl_->caps : RenderCapabilities{}; }

} // namespace mo2
