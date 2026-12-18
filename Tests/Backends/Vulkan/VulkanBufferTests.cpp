#include "VulkanBuffer.h"

#include "../../Fakes/Vulkan/FakeVulkanAllocator.h"
#include "../../Fakes/Vulkan/FakeVulkanBufferApi.h"
#include "../../TestSupport/TestHarness.h"

#include <vulkan/vulkan.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <string>

namespace {

VkMemoryType DeviceLocal() {
    VkMemoryType type{};
    type.propertyFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
    return type;
}

VkMemoryType HostVisible() {
    VkMemoryType type{};
    type.propertyFlags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT;
    return type;
}

VkMemoryType HostVisibleCoherent() {
    VkMemoryType type{};
    type.propertyFlags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    return type;
}

void ConfigureNonCoherent(sparrow::test::FakeVulkanBufferApi& api) {
    api.memoryProperties.memoryTypeCount = 2;
    api.memoryProperties.memoryTypes[0].propertyFlags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT;
    api.memoryProperties.memoryTypes[1].propertyFlags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    api.memoryTypeBits = 0b001;
    api.atomSize = 256;
}

struct BufferFixture {
    BufferFixture() {
        ConfigureNonCoherent(api);
        allocator = std::make_unique<sparrow::test::FakeVulkanAllocator>(
            api, sparrow::vulkan::DefaultVulkanTextureApi(), VK_NULL_HANDLE, reinterpret_cast<VkDevice>(0x1));
        context = std::make_shared<sparrow::vulkan::VulkanBufferContext>(*allocator);
    }

    auto Create(VkDeviceSize size) {
        return sparrow::vulkan::VulkanBuffer::Create({size, sparrow::rhi::BufferUsage::Vertex}, context).Value();
    }

    sparrow::test::FakeVulkanBufferApi api;
    std::unique_ptr<sparrow::test::FakeVulkanAllocator> allocator;
    std::shared_ptr<sparrow::vulkan::VulkanBufferContext> context;
};

}  // namespace

SP_TEST(memory_selector_requires_bits_and_host_visible) {
    VkPhysicalDeviceMemoryProperties properties{};
    properties.memoryTypeCount = 3;
    properties.memoryTypes[0] = DeviceLocal();
    properties.memoryTypes[1] = HostVisible();
    properties.memoryTypes[2] = HostVisibleCoherent();
    using sparrow::test::FakeVulkanAllocator;
    SP_CHECK(FakeVulkanAllocator::SelectMemoryType(0b110, properties, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT).Value() == 2);
    SP_CHECK(!FakeVulkanAllocator::SelectMemoryType(0b001, properties, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT));
}

SP_TEST(non_coherent_upload_flushes_atom_aligned_range) {
    BufferFixture fixture;
    auto b = fixture.Create(1024);
    std::array<std::byte, 20> bytes{};
    SP_CHECK(b->Upload(300, bytes.data(), bytes.size()));
    SP_CHECK(fixture.api.flushOffset == 256 && fixture.api.flushSize == 256);
}

SP_TEST(out_of_range_upload_never_maps) {
    BufferFixture fixture;
    auto b = fixture.Create(4);
    std::array<std::byte, 5> bytes{};
    SP_CHECK(!b->Upload(0, bytes.data(), bytes.size()));
    SP_CHECK(fixture.api.mapCalls == 0);
}

SP_TEST(vulkan_buffer_destroys_handle_before_memory) {
    BufferFixture fixture;
    {
        auto b = fixture.Create(8);
        SP_CHECK(b);
    }
    const auto& events = fixture.api.events_;
    auto destroyIt = std::find(events.begin(), events.end(), "DestroyBuffer");
    auto freeIt = std::find(events.begin(), events.end(), "FreeMemory");
    SP_CHECK(destroyIt != events.end() && freeIt != events.end() && destroyIt < freeIt);
}
