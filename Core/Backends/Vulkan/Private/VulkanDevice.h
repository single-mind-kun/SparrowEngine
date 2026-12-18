#pragma once

#include <Sparrow/Foundation/Result.h>
#include <Sparrow/RHI/Device.h>

#include "QueuePlanner.h"
#include "VulkanBindingLayout.h"
#include "VulkanBuffer.h"
#include "VulkanBufferApi.h"
#include "VulkanCommandApi.h"
#include "VulkanCommandList.h"
#include "VulkanDeviceApi.h"
#include "VulkanPipeline.h"
#include "VulkanPipelineApi.h"
#include "VulkanQueue.h"
#include "VulkanResourceBinding.h"
#include "VulkanSampler.h"
#include "VulkanShaderModule.h"
#include "VulkanSynchronization.h"
#include "VulkanTexture.h"

#include <atomic>
#include <memory>
#include <unordered_set>

namespace sparrow::vulkan {

class VulkanUploadQueue;
class VulkanSwapchainImages;

// Logical Device owner：持有 VkDevice，创建 Queue/Command/Buffer 等对象。
class VulkanDevice : public sparrow::rhi::IDevice {
public:
    VulkanDevice(const VulkanDevice&) = delete;
    VulkanDevice& operator=(const VulkanDevice&) = delete;

    static sparrow::Result<std::unique_ptr<VulkanDevice>> Create(
        VkInstance instance,
        IVulkanDeviceApi& api,
        IVulkanCommandApi& commandApi,
        IVulkanBufferApi& bufferApi,
        IVulkanPipelineApi& pipelineApi,
        const PhysicalDeviceInfo& info,
        const QueuePlan& plan,
        IVulkanTextureApi& textureApi = DefaultVulkanTextureApi(),
        IVulkanSamplerApi& samplerApi = DefaultVulkanSamplerApi(),
        IVulkanDescriptorApi& descriptorApi = DefaultVulkanDescriptorApi());

    ~VulkanDevice() override;

    std::unique_ptr<VulkanQueue> CreateVulkanGraphicsQueue();
    std::unique_ptr<VulkanQueue> CreateVulkanPresentQueue();

    sparrow::Result<std::unique_ptr<sparrow::rhi::IQueue>> CreateGraphicsQueue() override;
    Result<std::unique_ptr<rhi::IQueue>> CreatePresentQueue() override;
    Result<std::unique_ptr<rhi::IUploadQueue>> CreateUploadQueue() override;

    sparrow::Result<std::unique_ptr<sparrow::rhi::ICommandList>> CreateCommandList() override;
    sparrow::Result<std::unique_ptr<sparrow::rhi::IFence>> CreateFence() override;
    sparrow::Result<std::unique_ptr<sparrow::rhi::ISemaphore>> CreateBinarySemaphore() override;
    sparrow::Result<std::unique_ptr<sparrow::rhi::IBuffer>> CreateBuffer(const sparrow::rhi::BufferDesc& desc) override;
    Result<std::unique_ptr<rhi::ITexture>> CreateTexture(const rhi::TextureDesc& desc) override;
    Result<std::unique_ptr<rhi::ITextureView>> CreateTextureView(const rhi::ITexture& texture, const rhi::TextureViewDesc& desc) override;
    Result<std::unique_ptr<rhi::IResourceView>> CreateResourceView(const rhi::ITextureView& view, rhi::ResourceViewType type) override;
    Result<std::unique_ptr<rhi::IResourceView>> CreateResourceView(const rhi::IBuffer& buffer, const rhi::BufferViewDesc& desc) override;
    Result<std::unique_ptr<rhi::ISampler>> CreateSampler(const rhi::SamplerDesc& desc) override;
    Result<std::unique_ptr<rhi::IBindingLayout>> CreateBindingLayout(const rhi::BindingLayoutDesc& desc) override;
    Result<std::unique_ptr<rhi::IResourceBindingSet>> CreateResourceBindingSet(const rhi::ResourceBindingSetDesc& desc) override;
    sparrow::Result<std::unique_ptr<sparrow::rhi::IShaderModule>> CreateShaderModule(const sparrow::rhi::ShaderModuleDesc& desc) override;
    sparrow::Result<std::unique_ptr<sparrow::rhi::IGraphicsPipeline>> CreateGraphicsPipeline(const sparrow::rhi::GraphicsPipelineDesc& desc) override;

    VkDevice Handle() const { return device_; }
    const std::shared_ptr<VulkanSwapchainImages>& SwapchainImages() const { return swapchainImages_; }

private:
    friend class VulkanUploadQueue;
    VulkanDevice(IVulkanDeviceApi& api, IVulkanCommandApi& commandApi, IVulkanPipelineApi& pipelineApi,
        VkDevice device, VkQueue graphicsQueue, VkQueue presentQueue);
    Result<std::unique_ptr<VulkanCommandList>> AllocateCommandList(VulkanCommandPool& pool);

    IVulkanDeviceApi& api_;
    IVulkanCommandApi& commandApi_;
    IVulkanPipelineApi& pipelineApi_;
    VkDevice device_ = VK_NULL_HANDLE;
    VkQueue graphicsQueue_ = VK_NULL_HANDLE;
    VkQueue presentQueue_ = VK_NULL_HANDLE;
    std::shared_ptr<std::atomic<bool>> alive_;
    std::shared_ptr<std::mutex> queueMutex_ = std::make_shared<std::mutex>();
    std::shared_ptr<VulkanSwapchainImages> swapchainImages_;
    std::unique_ptr<VulkanCommandPool> commandPool_;
    std::unordered_set<VulkanUploadQueue*> uploadQueues_;
    std::uint32_t graphicsFamily_ = 0;
    std::unique_ptr<IVulkanAllocator> allocator_;
    std::shared_ptr<VulkanTextureContext> textures_;
    std::shared_ptr<VulkanBufferContext> buffers_;
    std::shared_ptr<VulkanSamplerContext> samplers_;
    std::shared_ptr<VulkanBindingLayoutContext> bindingLayouts_;
    std::shared_ptr<VulkanDescriptorContext> descriptors_;
    VkPhysicalDevice physicalDevice_ = VK_NULL_HANDLE;
    std::uint32_t maxColorAttachments_ = 0;
    rhi::BufferViewLimits constantViewLimits_{1, 0};
    rhi::BufferViewLimits storageViewLimits_{1, 0};
    std::uint32_t maxBoundDescriptorSets_ = 0;
    std::uint32_t maxPushConstantSize_ = 0;
};

}  // namespace sparrow::vulkan
