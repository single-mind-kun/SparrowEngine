#pragma once

#include "VulkanCommandList.h"

#include <Sparrow/RHI/UploadQueue.h>

namespace sparrow::vulkan {

class VulkanDevice;

class VulkanUploadQueue final : public rhi::IUploadQueue {
public:
    VulkanUploadQueue(VulkanDevice& device, std::unique_ptr<VulkanCommandPool> pool);
    ~VulkanUploadQueue() override;

    Result<void> EnqueueBuffer(const rhi::IBuffer& target, std::uint64_t offset, const std::byte* data, std::size_t size) override;
    Result<void> EnqueueTexture(const rhi::ITexture& target, const rhi::TextureUploadRegion& region,
        const std::byte* data, std::size_t size) override;
    Result<rhi::UploadTicket> Submit() override;
    Result<bool> Poll(rhi::UploadTicket ticket) override;

    void Close();

private:
    struct Copy;
    struct InFlight;

    Result<std::size_t> Append(Copy copy, std::size_t size);
    Result<void> Record(VulkanCommandList& command, VkBuffer staging, const Copy& copy);

    VulkanDevice* device_;
    std::unique_ptr<VulkanCommandPool> pool_;
    std::vector<Copy> pending_;
    std::vector<std::byte> bytes_;
    std::unique_ptr<InFlight> active_;
    std::uint64_t submitted_ = 0;
    std::uint64_t completed_ = 0;
};

}  // namespace sparrow::vulkan
