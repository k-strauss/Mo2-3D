#include "mo2/render/directx12_device.hpp"

#include <utility>

#if defined(_WIN32) && defined(MO2_HAS_DIRECTX12)
#include <windows.h>
#include <string>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl/client.h>
#endif

namespace mo2 {

#if defined(_WIN32) && defined(MO2_HAS_DIRECTX12)
namespace {
std::string adapter_name_utf8(const wchar_t* name) {
    if (!name) return {};
    const int count = WideCharToMultiByte(CP_UTF8, 0, name, -1, nullptr, 0, nullptr, nullptr);
    if (count <= 1) return {};
    std::string result(static_cast<std::size_t>(count), '\\0');
    WideCharToMultiByte(CP_UTF8, 0, name, -1, result.data(), count, nullptr, nullptr);
    result.resize(static_cast<std::size_t>(count - 1));
    return result;
}
}
#endif

struct DirectX12Device::Impl {
    std::string name;
    std::uint32_t level{0};
    RenderCapabilities caps{};
    bool ready{false};
#if defined(_WIN32) && defined(MO2_HAS_DIRECTX12)
    Microsoft::WRL::ComPtr<IDXGIFactory6> factory;
    Microsoft::WRL::ComPtr<IDXGIAdapter1> adapter;
    Microsoft::WRL::ComPtr<ID3D12Device> device;
    Microsoft::WRL::ComPtr<ID3D12CommandQueue> graphics_queue;
#endif
};

DirectX12Device::DirectX12Device() : impl_(std::make_unique<Impl>()) {}
DirectX12Device::~DirectX12Device() { shutdown(); }
DirectX12Device::DirectX12Device(DirectX12Device&&) noexcept = default;
DirectX12Device& DirectX12Device::operator=(DirectX12Device&& other) noexcept {
    if (this != &other) {
        shutdown();
        impl_ = std::move(other.impl_);
    }
    return *this;
}

bool DirectX12Device::sdk_available() noexcept {
#if defined(_WIN32) && defined(MO2_HAS_DIRECTX12)
    return true;
#else
    return false;
#endif
}

bool DirectX12Device::initialize(std::string* error) {
    if (!impl_) impl_ = std::make_unique<Impl>();
    shutdown();
#if defined(_WIN32) && defined(MO2_HAS_DIRECTX12)
    UINT factory_flags = 0;
#if defined(_DEBUG)
    factory_flags |= DXGI_CREATE_FACTORY_DEBUG;
#endif
    HRESULT hr = CreateDXGIFactory2(factory_flags, IID_PPV_ARGS(&impl_->factory));
    if (FAILED(hr)) {
        if (error) *error = "CreateDXGIFactory2 a échoué (HRESULT " + std::to_string(static_cast<unsigned long>(hr)) + ").";
        shutdown();
        return false;
    }

    for (UINT index = 0; ; ++index) {
        Microsoft::WRL::ComPtr<IDXGIAdapter1> candidate;
        hr = impl_->factory->EnumAdapterByGpuPreference(index, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE,
                                                         IID_PPV_ARGS(&candidate));
        if (hr == DXGI_ERROR_NOT_FOUND) break;
        if (FAILED(hr)) continue;
        DXGI_ADAPTER_DESC1 desc{};
        if (FAILED(candidate->GetDesc1(&desc)) || (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)) continue;
        Microsoft::WRL::ComPtr<ID3D12Device> probe;
        if (SUCCEEDED(D3D12CreateDevice(candidate.Get(), D3D_FEATURE_LEVEL_12_0,
                                        IID_PPV_ARGS(&probe)))) {
            impl_->adapter = candidate;
            impl_->device = probe;
            impl_->level = D3D_FEATURE_LEVEL_12_0;
            impl_->name = adapter_name_utf8(desc.Description);
            break;
        }
        if (SUCCEEDED(D3D12CreateDevice(candidate.Get(), D3D_FEATURE_LEVEL_11_0,
                                        IID_PPV_ARGS(&probe)))) {
            impl_->adapter = candidate;
            impl_->device = probe;
            impl_->level = D3D_FEATURE_LEVEL_11_0;
            impl_->name = adapter_name_utf8(desc.Description);
            break;
        }
    }
    if (!impl_->device) {
        if (error) *error = "Aucun adaptateur matériel compatible Direct3D 12 n'a été trouvé.";
        shutdown();
        return false;
    }

    D3D12_COMMAND_QUEUE_DESC queue_desc{};
    queue_desc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    hr = impl_->device->CreateCommandQueue(&queue_desc, IID_PPV_ARGS(&impl_->graphics_queue));
    if (FAILED(hr)) {
        if (error) *error = "La création de la file graphique Direct3D 12 a échoué.";
        shutdown();
        return false;
    }
    D3D12_FEATURE_DATA_D3D12_OPTIONS options{};
    impl_->caps.supports_compute = true;
    impl_->caps.max_texture_size = D3D12_REQ_TEXTURE2D_U_OR_V_DIMENSION;
    impl_->caps.max_color_attachments = D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT;
    impl_->ready = true;
    (void)options;
    return true;
#else
    if (error) *error = "Le backend Direct3D 12 est disponible uniquement sous Windows avec le SDK DirectX 12.";
    return false;
#endif
}

void DirectX12Device::shutdown() noexcept {
    if (!impl_) return;
#if defined(_WIN32) && defined(MO2_HAS_DIRECTX12)
    impl_->graphics_queue.Reset();
    impl_->device.Reset();
    impl_->adapter.Reset();
    impl_->factory.Reset();
#endif
    impl_->ready = false;
    impl_->name.clear();
    impl_->level = 0;
    impl_->caps = {};
}

bool DirectX12Device::initialized() const noexcept { return impl_ && impl_->ready; }
const std::string& DirectX12Device::device_name() const noexcept {
    static const std::string empty;
    return impl_ ? impl_->name : empty;
}
std::uint32_t DirectX12Device::feature_level() const noexcept { return impl_ ? impl_->level : 0; }
RenderCapabilities DirectX12Device::capabilities() const noexcept { return impl_ ? impl_->caps : RenderCapabilities{}; }

} // namespace mo2
