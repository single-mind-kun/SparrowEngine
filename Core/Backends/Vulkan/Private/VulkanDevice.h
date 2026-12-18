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

namespace sparrow::vulkan {

// Logical Device owner：持有 VkDevice，创建 Queue/Command/Buffer 等对象。
class VulkanDevice : public sparrow::rhi::IDevice {
public:
    VulkanDevice(const VulkanDevice&) = delete;
    VulkanDevice& operator=(const VulkanDevice&) = delete;

    static sparrow::Result<std::unique_ptr<VulkanDevice>> Create(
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

private:
    VulkanDevice(IVulkanDeviceApi& api, IVulkanCommandApi& commandApi, IVulkanBufferApi& bufferApi, IVulkanPipelineApi& pipelineApi, VkDevice device, VkQueue graphicsQueue, VkQueue presentQueue);

    IVulkanDeviceApi& api_;
    IVulkanCommandApi& commandApi_;
    IVulkanBufferApi& bufferApi_;
    IVulkanPipelineApi& pipelineApi_;
    VkDevice device_ = VK_NULL_HANDLE;
    VkQueue graphicsQueue_ = VK_NULL_HANDLE;
    VkQueue presentQueue_ = VK_NULL_HANDLE;
    std::shared_ptr<std::atomic<bool>> alive_;
    std::unique_ptr<VulkanCommandPool> commandPool_;
    std::shared_ptr<VulkanTextureContext> textures_;
    std::shared_ptr<VulkanBufferContext> buffers_;
    std::shared_ptr<VulkanSamplerContext> samplers_;
    std::shared_ptr<VulkanBindingLayoutContext> bindingLayouts_;
    std::shared_ptr<VulkanDescriptorContext> descriptors_;
    VkPhysicalDevice physicalDevice_ = VK_NULL_HANDLE;
    VkPhysicalDeviceMemoryProperties memoryProperties_{};
    std::uint64_t nonCoherentAtomSize_ = 1;
    std::uint32_t maxColorAttachments_ = 0;
    rhi::BufferViewLimits constantViewLimits_{1, 0};
    rhi::BufferViewLimits storageViewLimits_{1, 0};
    std::uint32_t maxBoundDescriptorSets_ = 0;
    std::uint32_t maxPushConstantSize_ = 0;
};

}  // namespace sparrow::vulkan
