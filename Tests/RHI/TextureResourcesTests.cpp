#include <Sparrow/RHI/Texture.h>

#include "VulkanDevice.h"

#include "../Fakes/RHI/FakeDevice.h"
#include "../Fakes/Vulkan/FakeVulkanBufferApi.h"
#include "../Fakes/Vulkan/FakeVulkanCommandApi.h"
#include "../Fakes/Vulkan/FakeVulkanDeviceApi.h"
#include "../Fakes/Vulkan/FakeVulkanPipelineApi.h"
#include "../TestSupport/TestHarness.h"

#include <string>
#include <vector>

namespace {

using namespace sparrow::rhi;
using sparrow::ErrorCode;

class TextureApi final : public sparrow::vulkan::IVulkanTextureApi {
public:
    VkResult GetImageFormatProperties(VkPhysicalDevice, VkFormat, VkImageType, VkImageUsageFlags,
                                      VkImageCreateFlags, VkImageFormatProperties* out) override {
        *out = {{4096, 4096, 256}, 13, 256, VK_SAMPLE_COUNT_1_BIT, 1ULL << 30};
        return formatResult;
    }

    VkResult CreateImage(VkDevice, const VkImageCreateInfo* info, VkImage* out) override {
        lastImage = *info;
        events.emplace_back("image");
        *out = reinterpret_cast<VkImage>(1);
        return VK_SUCCESS;
    }

    void GetImageMemoryRequirements(VkDevice, VkImage, VkMemoryRequirements* out) override {
        *out = {1024, 1, 1};
    }

    VkResult BindImageMemory(VkDevice, VkImage, VkDeviceMemory) override { return bindResult; }
    void DestroyImage(VkDevice, VkImage) override { events.emplace_back("destroy-image"); }

    VkResult CreateImageView(VkDevice, const VkImageViewCreateInfo* info, VkImageView* out) override {
        lastView = *info;
        events.emplace_back("view");
        if (viewResult == VK_SUCCESS) {
            *out = reinterpret_cast<VkImageView>(3);
        }
        return viewResult;
    }

    void DestroyImageView(VkDevice, VkImageView) override { events.emplace_back("destroy-view"); }

    VkResult formatResult = VK_SUCCESS;
    VkResult bindResult = VK_SUCCESS;
    VkResult viewResult = VK_SUCCESS;
    VkImageCreateInfo lastImage{};
    VkImageViewCreateInfo lastView{};
    std::vector<std::string> events;
};

struct DeviceFixture {
    sparrow::test::FakeVulkanDeviceApi deviceApi;
    sparrow::test::FakeVulkanCommandApi commandApi;
    sparrow::test::FakeVulkanBufferApi bufferApi;
    sparrow::test::FakeVulkanPipelineApi pipelineApi;
    TextureApi textureApi;

    std::unique_ptr<sparrow::vulkan::VulkanDevice> CreateDevice() {
        bufferApi.memoryProperties.memoryTypeCount = 1;
        bufferApi.memoryProperties.memoryTypes[0].propertyFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
        sparrow::vulkan::PhysicalDeviceInfo adapter;
        sparrow::vulkan::QueuePlan plan;
        plan.uniqueFamilies = {0};
        return sparrow::vulkan::VulkanDevice::Create(
            VK_NULL_HANDLE, deviceApi, commandApi, bufferApi, pipelineApi, adapter, plan, textureApi).Value();
    }
};

TextureDesc CubeDesc() {
    return {TextureDimension::Cube, TextureFormat::Rgba8Unorm, TextureUsage::Sampled, {32, 32, 1}, 6, 6};
}

}  // namespace

SP_TEST(texture_rejects_invalid_cube_and_mip_count_in_both_backends) {
    sparrow::test::FakeDevice fake;
    DeviceFixture fixture;
    auto vulkan = fixture.CreateDevice();
    for (auto* device : {static_cast<IDevice*>(&fake), static_cast<IDevice*>(vulkan.get())}) {
        auto desc = CubeDesc();
        desc.arrayLayers = 5;
        auto result = device->CreateTexture(desc);
        SP_CHECK(!result && result.ErrorValue().code == ErrorCode::InvalidArgument);
        desc.arrayLayers = 6;
        desc.mipLevels = 7;
        result = device->CreateTexture(desc);
        SP_CHECK(!result && result.ErrorValue().code == ErrorCode::InvalidArgument);
    }
    SP_CHECK(fixture.textureApi.events.empty());
    SP_CHECK(fixture.bufferApi.events_.empty());
}

SP_TEST(texture_view_checks_subresources_aspect_and_owner) {
    sparrow::test::FakeDevice fake;
    DeviceFixture fixture;
    auto vulkan = fixture.CreateDevice();
    for (auto* device : {static_cast<IDevice*>(&fake), static_cast<IDevice*>(vulkan.get())}) {
        auto texture = device->CreateTexture({
            TextureDimension::Texture2DArray, TextureFormat::D32Float,
            TextureUsage::DepthAttachment, {32, 16, 1}, 2, 4
        }).Value();
        auto result = device->CreateTextureView(*texture, {TextureAspect::Depth, 0, 1, 3, 2});
        SP_CHECK(!result && result.ErrorValue().code == ErrorCode::OutOfRange);
        result = device->CreateTextureView(*texture, {TextureAspect::Color, 0, 1, 0, 1});
        SP_CHECK(!result && result.ErrorValue().code == ErrorCode::InvalidArgument);
        auto view = device->CreateTextureView(*texture, {TextureAspect::Depth, 1, 1, 2, 2});
        SP_CHECK(view && view.Value()->Description().firstMip == 1);
        sparrow::test::FakeDevice foreign;
        result = foreign.CreateTextureView(*texture, {TextureAspect::Depth, 0, 1, 0, 1});
        SP_CHECK(!result && result.ErrorValue().code == ErrorCode::InvalidHandle);
    }
    SP_CHECK(fixture.textureApi.lastView.format == VK_FORMAT_D32_SFLOAT);
    SP_CHECK(fixture.textureApi.lastView.subresourceRange.aspectMask == VK_IMAGE_ASPECT_DEPTH_BIT);
    SP_CHECK(fixture.textureApi.lastView.subresourceRange.layerCount == 2);
}

SP_TEST(vulkan_texture_view_retains_bound_image_until_view_is_destroyed) {
    DeviceFixture fixture;
    auto device = fixture.CreateDevice();
    auto texture = device->CreateTexture(CubeDesc()).Value();
    auto view = device->CreateTextureView(*texture, {TextureAspect::Color, 0, 6, 0, 6}).Value();
    texture.reset();
    SP_CHECK(view->TextureDescription().format == TextureFormat::Rgba8Unorm);
    SP_CHECK(fixture.textureApi.lastImage.flags == VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT);
    SP_CHECK(fixture.textureApi.lastView.viewType == VK_IMAGE_VIEW_TYPE_CUBE);
    SP_CHECK(fixture.textureApi.events == std::vector<std::string>{"image", "view"});
    view.reset();
    SP_CHECK(fixture.textureApi.events == std::vector<std::string>{"image", "view", "destroy-view", "destroy-image"});
    SP_CHECK(fixture.bufferApi.events_ == std::vector<std::string>{"AllocateMemory", "FreeMemory"});
}

SP_TEST(vulkan_texture_bind_failure_frees_allocated_image_and_memory) {
    DeviceFixture fixture;
    auto device = fixture.CreateDevice();
    fixture.textureApi.bindResult = VK_ERROR_OUT_OF_DEVICE_MEMORY;
    const auto result = device->CreateTexture(CubeDesc());
    SP_CHECK(!result && result.ErrorValue().code == ErrorCode::BackendFailure);
    SP_CHECK(result.ErrorValue().context == "vkBindImageMemory");
    SP_CHECK(fixture.textureApi.events == std::vector<std::string>{"image", "destroy-image"});
    SP_CHECK(fixture.bufferApi.events_ == std::vector<std::string>{"AllocateMemory", "FreeMemory"});
}

SP_TEST(vulkan_sampled_resource_view_owns_the_native_view_and_image) {
    DeviceFixture fixture;
    auto device = fixture.CreateDevice();
    auto texture = device->CreateTexture(CubeDesc()).Value();
    auto imageView = device->CreateTextureView(*texture, {}).Value();
    auto resource = device->CreateResourceView(*imageView, ResourceViewType::SampledTexture);
    SP_CHECK(resource && !resource.Value()->BufferRange());
    imageView.reset();
    texture.reset();
    SP_CHECK(fixture.textureApi.events == std::vector<std::string>{"image", "view"});
    resource.Value().reset();
    SP_CHECK(fixture.textureApi.events == std::vector<std::string>{"image", "view", "destroy-view", "destroy-image"});
}

SP_TEST(vulkan_texture_rejects_unsupported_format_and_view_failures_leave_image_valid) {
    DeviceFixture fixture;
    auto device = fixture.CreateDevice();
    fixture.textureApi.formatResult = VK_ERROR_FORMAT_NOT_SUPPORTED;
    const auto unsupported = device->CreateTexture(CubeDesc());
    SP_CHECK(!unsupported && unsupported.ErrorValue().code == ErrorCode::Unsupported);
    SP_CHECK(fixture.textureApi.events.empty());
    fixture.textureApi.formatResult = VK_SUCCESS;
    auto texture = device->CreateTexture(CubeDesc()).Value();
    fixture.textureApi.viewResult = VK_ERROR_OUT_OF_HOST_MEMORY;
    const auto failed = device->CreateTextureView(*texture, {});
    SP_CHECK(!failed && failed.ErrorValue().code == ErrorCode::BackendFailure);
    fixture.textureApi.viewResult = VK_SUCCESS;
    SP_CHECK(device->CreateTextureView(*texture, {}));
}

SP_TEST(vulkan_device_reclaims_live_texture_views_before_images) {
    DeviceFixture fixture;
    auto device = fixture.CreateDevice();
    auto texture = device->CreateTexture(CubeDesc()).Value();
    auto view = device->CreateTextureView(*texture, {}).Value();
    device.reset();
    const std::vector<std::string> expected{"image", "view", "destroy-view", "destroy-image"};
    SP_CHECK(fixture.textureApi.events == expected);
    SP_CHECK(fixture.bufferApi.events_ == std::vector<std::string>{"AllocateMemory", "FreeMemory"});
    view.reset();
    texture.reset();
    SP_CHECK(fixture.textureApi.events == expected);
}
