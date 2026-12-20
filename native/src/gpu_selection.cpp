#include "mo2/render/gpu_selection.hpp"

#include <algorithm>

namespace mo2 {
namespace {
bool meets_requirements(const GpuAdapterInfo& adapter,
                        const GpuSelectionPolicy& policy) {
    const auto& caps = adapter.capabilities;
    return adapter.id != 0 &&
           adapter.dedicated_memory_mb >= policy.minimum_dedicated_memory_mb &&
           caps.max_texture_size >= policy.minimum_texture_size &&
           caps.max_color_attachments >= policy.minimum_color_attachments &&
           (!policy.require_compute || caps.supports_compute) &&
           (!policy.require_ray_tracing || caps.supports_ray_tracing) &&
           (!policy.require_bindless_resources || caps.supports_bindless_resources);
}
}

std::vector<GpuAdapterInfo> select_gpu_adapters(
    const std::vector<GpuAdapterInfo>& available,
    const GpuSelectionPolicy& policy) {
    if (policy.maximum_adapters == 0) return {};
    std::vector<GpuAdapterInfo> candidates;
    candidates.reserve(available.size());
    for (const auto& adapter : available) {
        if (meets_requirements(adapter, policy)) candidates.push_back(adapter);
    }
    std::stable_sort(candidates.begin(), candidates.end(),
        [&policy](const GpuAdapterInfo& lhs, const GpuAdapterInfo& rhs) {
            if (policy.prefer_discrete && lhs.discrete != rhs.discrete) {
                return lhs.discrete > rhs.discrete;
            }
            if (lhs.dedicated_memory_mb != rhs.dedicated_memory_mb) {
                return lhs.dedicated_memory_mb > rhs.dedicated_memory_mb;
            }
            if (lhs.name != rhs.name) return lhs.name < rhs.name;
            return lhs.id < rhs.id;
        });
    if (candidates.size() > policy.maximum_adapters) {
        candidates.resize(policy.maximum_adapters);
    }
    return candidates;
}

RenderValidationReport validate_render_capabilities(
    const RenderCapabilities& capabilities,
    const GpuSelectionPolicy& requirements) {
    RenderValidationReport report;
    if (capabilities.max_texture_size < requirements.minimum_texture_size) {
        report.issues.emplace_back("Taille maximale de texture insuffisante.");
    }
    if (capabilities.max_color_attachments < requirements.minimum_color_attachments) {
        report.issues.emplace_back("Nombre de pièces jointes couleur insuffisant.");
    }
    if (requirements.require_compute && !capabilities.supports_compute) {
        report.issues.emplace_back("Le calcul GPU (compute) est requis mais indisponible.");
    }
    if (requirements.require_ray_tracing && !capabilities.supports_ray_tracing) {
        report.issues.emplace_back("Le ray tracing est requis mais indisponible.");
    }
    if (requirements.require_bindless_resources && !capabilities.supports_bindless_resources) {
        report.issues.emplace_back("Les ressources bindless sont requises mais indisponibles.");
    }
    report.compatible = report.issues.empty();
    return report;
}

} // namespace mo2
