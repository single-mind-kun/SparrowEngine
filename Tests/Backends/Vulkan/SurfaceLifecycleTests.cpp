#include "VulkanBackend.h"
#include "VulkanSurface.h"

#include "../../Fakes/Vulkan/FakeVulkanInstanceApi.h"
#include "../../TestSupport/TestHarness.h"

#include <Sparrow/Platform/NativeWindowHandle.h>
#include <Sparrow/RHI/Types.h>

#include <memory>
#include <string>
#include <vector>

namespace {

std::unique_ptr<sparrow::vulkan::VulkanBackend> MakeCompleteBackend(sparrow::test::FakeVulkanInstanceApi& api) {
    sparrow::rhi::BackendCreateDesc desc;
    desc.backend = sparrow::rhi::GraphicsBackend::Vulkan;
    desc.enableValidation = true;
    auto backend = sparrow::vulkan::VulkanBackend::Create(api, desc).Value();
    auto handle = sparrow::platform::NativeWindowHandle::TryWindows(reinterpret_cast<void*>(0x10), reinterpret_cast<void*>(0x20)).Value();
    auto result = backend->CreateSurface(handle);
    SP_CHECK(result);
    return backend;
}

}  // namespace

SP_TEST(surface_rejects_invalid_native_handle_without_vk_call) {
    sparrow::test::FakeVulkanInstanceApi api = sparrow::test::FullyCapableApi();
    sparrow::rhi::BackendCreateDesc desc;
    desc.backend = sparrow::rhi::GraphicsBackend::Vulkan;
    auto backend = sparrow::vulkan::VulkanBackend::Create(api, desc).Value();
    auto result = sparrow::vulkan::VulkanSurface::Create(api, backend->InstanceHandle(), sparrow::platform::NativeWindowHandle{});
    SP_CHECK(!result && api.createSurfaceCalls == 0);
}

SP_TEST(backend_destroys_surface_messenger_instance_in_order) {
    sparrow::test::FakeVulkanInstanceApi api = sparrow::test::FullyCapableApi();
    {
        auto backend = MakeCompleteBackend(api);
        SP_CHECK(backend);
    }
    SP_CHECK(api.events_ == std::vector<std::string>{"DestroySurface", "DestroyMessenger", "DestroyInstance"});
}
