#include "mo2/render/gpu_selection.hpp"

#include <cassert>
#include <vector>

namespace {
mo2::GpuAdapterInfo make_adapter(std::uint64_t id, const char* name,
                                 bool discrete, std::uint64_t memory,
                                 bool compute, bool ray_tracing) {
    mo2::GpuAdapterInfo adapter;
    adapter.id = id;
    adapter.name = name;
    adapter.backend = mo2::RenderBackendType::Vulkan;
    adapter.discrete = discrete;
    adapter.dedicated_memory_mb = memory;
    adapter.capabilities.supports_compute = compute;
    adapter.capabilities.supports_ray_tracing = ray_tracing;
    adapter.capabilities.supports_bindless_resources = true;
    adapter.capabilities.max_texture_size = 16384;
    adapter.capabilities.max_color_attachments = 8;
    return adapter;
}
}

int main() {
    const std::vector<mo2::GpuAdapterInfo> adapters{
        make_adapter(1, "Integrated", false, 512, true, false),
        make_adapter(2, "Discrete midrange", true, 4096, true, false),
        make_adapter(3, "Discrete high-end", true, 12288, true, true),
        make_adapter(0, "Invalid identity", true, 24000, true, true)
    };

    mo2::GpuSelectionPolicy policy;
    policy.maximum_adapters = 2;
    policy.minimum_dedicated_memory_mb = 1024;
    policy.require_compute = true;
    const auto selected = mo2::select_gpu_adapters(adapters, policy);
    assert(selected.size() == 2);
    assert(selected[0].id == 3);
    assert(selected[1].id == 2);

    policy.require_ray_tracing = true;
    const auto ray_tracing_selected = mo2::select_gpu_adapters(adapters, policy);
    assert(ray_tracing_selected.size() == 1);
    assert(ray_tracing_selected.front().id == 3);

    policy.maximum_adapters = 0;
    assert(mo2::select_gpu_adapters(adapters, policy).empty());

    mo2::RenderCapabilities capabilities;
    capabilities.supports_compute = true;
    capabilities.supports_ray_tracing = false;
    capabilities.supports_bindless_resources = true;
    capabilities.max_texture_size = 8192;
    capabilities.max_color_attachments = 4;

    mo2::GpuSelectionPolicy requirements;
    requirements.minimum_texture_size = 4096;
    requirements.minimum_color_attachments = 4;
    requirements.require_compute = true;
    requirements.require_bindless_resources = true;
    auto report = mo2::validate_render_capabilities(capabilities, requirements);
    assert(report.compatible && report.issues.empty());

    requirements.minimum_texture_size = 16384;
    requirements.minimum_color_attachments = 8;
    requirements.require_ray_tracing = true;
    report = mo2::validate_render_capabilities(capabilities, requirements);
    assert(!report.compatible);
    assert(report.issues.size() == 3);

    mo2::RenderCapabilities full_capabilities;
    full_capabilities.supports_compute = true;
    full_capabilities.supports_ray_tracing = true;
    full_capabilities.supports_bindless_resources = true;
    full_capabilities.max_texture_size = 16384;
    full_capabilities.max_color_attachments = 8;
    report = mo2::validate_render_capabilities(full_capabilities, requirements);
    assert(report.compatible);
}
