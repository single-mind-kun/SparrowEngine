#include "VulkanBuffer.h"

#include "../../Fakes/Vulkan/FakeVulkanBufferApi.h"
#include "../../TestSupport/TestHarness.h"

#include <vulkan/vulkan.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <string>
#include <vector>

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

}  // namespace

SP_TEST(memory_selector_requires_bits_and_host_visible) {
    auto types = std::vector<VkMemoryType>{DeviceLocal(), HostVisible(), HostVisibleCoherent()};
    SP_CHECK(sparrow::vulkan::SelectMemoryType(0b110, types, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT).Value() == 2);
    SP_CHECK(!sparrow::vulkan::SelectMemoryType(0b001, types, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT));
}

SP_TEST(non_coherent_upload_flushes_atom_aligned_range) {
    sparrow::test::FakeVulkanBufferApi api;
    ConfigureNonCoherent(api);
    auto b = sparrow::vulkan::VulkanBuffer::Create(api, reinterpret_cast<VkDevice>(0x1), api.memoryProperties, api.atomSize, {1024, sparrow::rhi::BufferUsage::Vertex, sparrow::rhi::MemoryAccess::CpuToGpu}).Value();
    std::array<std::byte, 20> bytes{};
    SP_CHECK(b->Upload(300, bytes.data(), bytes.size()));
    SP_CHECK(api.flushOffset == 256 && api.flushSize == 256);
}

SP_TEST(out_of_range_upload_never_maps) {
    sparrow::test::FakeVulkanBufferApi api;
    ConfigureNonCoherent(api);
    auto b = sparrow::vulkan::VulkanBuffer::Create(api, reinterpret_cast<VkDevice>(0x1), api.memoryProperties, api.atomSize, {4, sparrow::rhi::BufferUsage::Vertex, sparrow::rhi::MemoryAccess::CpuToGpu}).Value();
    std::array<std::byte, 5> bytes{};
    SP_CHECK(!b->Upload(0, bytes.data(), bytes.size()));
    SP_CHECK(api.mapCalls == 0);
}

SP_TEST(vulkan_buffer_destroys_handle_before_memory) {
    sparrow::test::FakeVulkanBufferApi api;
    ConfigureNonCoherent(api);
    {
        auto b = sparrow::vulkan::VulkanBuffer::Create(api, reinterpret_cast<VkDevice>(0x1), api.memoryProperties, api.atomSize, {8, sparrow::rhi::BufferUsage::Vertex, sparrow::rhi::MemoryAccess::CpuToGpu}).Value();
        SP_CHECK(b);
    }
    auto destroyIt = std::find(api.events_.begin(), api.events_.end(), "DestroyBuffer");
    auto freeIt = std::find(api.events_.begin(), api.events_.end(), "FreeMemory");
    SP_CHECK(destroyIt != api.events_.end() && freeIt != api.events_.end() && destroyIt < freeIt);
}
