#pragma once

#include "mo2/render/render_backend.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace mo2 {

struct GpuAdapterInfo {
    std::uint64_t id{0};
    std::string name;
    RenderBackendType backend{RenderBackendType::Custom};
    bool discrete{false};
    std::uint64_t dedicated_memory_mb{0};
    RenderCapabilities capabilities{};
};

struct GpuSelectionPolicy {
    std::size_t maximum_adapters{1};
    bool prefer_discrete{true};
    std::uint64_t minimum_dedicated_memory_mb{0};
    std::uint32_t minimum_texture_size{0};
    std::uint32_t minimum_color_attachments{1};
    bool require_compute{false};
    bool require_ray_tracing{false};
    bool require_bindless_resources{false};
};

struct RenderValidationReport {
    bool compatible{false};
    std::vector<std::string> issues;
};

// Selects from adapter descriptors supplied by a platform/backend enumerator.
// It does not enumerate hardware or create GPU devices itself.
std::vector<GpuAdapterInfo> select_gpu_adapters(
    const std::vector<GpuAdapterInfo>& available,
    const GpuSelectionPolicy& policy);

RenderValidationReport validate_render_capabilities(
    const RenderCapabilities& capabilities,
    const GpuSelectionPolicy& requirements);

} // namespace mo2
