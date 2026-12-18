#include "VulkanDevice.h"
#include "VulkanResourceView.h"
#include "VulkanSwapchain.h"
#include "VulkanUploadQueue.h"

#include <string>
#include <utility>
#include <vector>

namespace sparrow::vulkan {

sparrow::Result<std::unique_ptr<VulkanDevice>> VulkanDevice::Create(
    VkInstance instance,
    IVulkanDeviceApi& api,
    IVulkanCommandApi& commandApi,
    IVulkanBufferApi& bufferApi,
    IVulkanPipelineApi& pipelineApi,
    const PhysicalDeviceInfo& info,
    const QueuePlan& plan,
    IVulkanTextureApi& textureApi,
    IVulkanSamplerApi& samplerApi,
    IVulkanDescriptorApi& descriptorApi) {
    std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;
    queueCreateInfos.reserve(plan.uniqueFamilies.size());
    const float priority = 1.0f;
    for (const auto familyIndex : plan.uniqueFamilies) {
        VkDeviceQueueCreateInfo queueInfo{};
        queueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queueInfo.queueFamilyIndex = familyIndex;
        queueInfo.queueCount = 1;
        queueInfo.pQueuePriorities = &priority;
        queueCreateInfos.push_back(queueInfo);
    }

    VkPhysicalDeviceDynamicRenderingFeatures dynamicRendering{};
    dynamicRendering.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES;
    dynamicRendering.dynamicRendering = VK_TRUE;
    VkPhysicalDeviceSynchronization2Features synchronization{};
    synchronization.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SYNCHRONIZATION_2_FEATURES;
    synchronization.synchronization2 = VK_TRUE;
    dynamicRendering.pNext = &synchronization;

    const char* enabledExtensions[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};

    VkPhysicalDeviceFeatures enabledFeatures{};
    enabledFeatures.samplerAnisotropy = info.samplerAnisotropy ? VK_TRUE : VK_FALSE;

    VkDeviceCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    createInfo.pNext = &dynamicRendering;
    createInfo.queueCreateInfoCount = static_cast<std::uint32_t>(queueCreateInfos.size());
    createInfo.pQueueCreateInfos = queueCreateInfos.data();
    createInfo.enabledExtensionCount = 1;
    createInfo.ppEnabledExtensionNames = enabledExtensions;
    createInfo.pEnabledFeatures = &enabledFeatures;

    VkDevice device = VK_NULL_HANDLE;
    const VkResult result = api.CreateDevice(info.stableId, &createInfo, &device);
    if (result != VK_SUCCESS) {
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "vkCreateDevice failed: " + std::to_string(result)}
            .WithContext("vkCreateDevice");
    }

    VkQueue graphicsQueue = VK_NULL_HANDLE;
    VkQueue presentQueue = VK_NULL_HANDLE;
    api.GetDeviceQueue(device, plan.graphicsFamily, 0, &graphicsQueue);
    api.GetDeviceQueue(device, plan.presentFamily, 0, &presentQueue);

    auto owner = std::unique_ptr<VulkanDevice>(new VulkanDevice(api, commandApi, pipelineApi, device, graphicsQueue, presentQueue));

    auto commandPool = VulkanCommandPool::Create(commandApi, device, plan.graphicsFamily);
    if (!commandPool) {
        return commandPool.ErrorValue();
    }
    owner->commandPool_ = std::move(commandPool).Value();
    owner->graphicsFamily_ = plan.graphicsFamily;

    owner->physicalDevice_ = api.PhysicalDeviceHandle(info.stableId);
    auto allocator = api.CreateAllocator(instance, owner->physicalDevice_, device, bufferApi, textureApi);
    if (!allocator) {
        return allocator.ErrorValue();
    }
    owner->allocator_ = std::move(allocator).Value();
    owner->textures_ = std::make_shared<VulkanTextureContext>(
        textureApi, *owner->allocator_, device, owner->physicalDevice_);
    owner->buffers_ = std::make_shared<VulkanBufferContext>(*owner->allocator_);
    owner->samplers_ = std::make_shared<VulkanSamplerContext>(
        samplerApi, device, info.samplerAnisotropy, info.maxSamplerAnisotropy);
    owner->bindingLayouts_ = std::make_shared<VulkanBindingLayoutContext>(pipelineApi, device);
    owner->descriptors_ = std::make_shared<VulkanDescriptorContext>(descriptorApi, device);
    VkPhysicalDeviceProperties properties{};
    bufferApi.GetPhysicalDeviceProperties(owner->physicalDevice_, &properties);
    owner->maxColorAttachments_ = properties.limits.maxColorAttachments;
    owner->constantViewLimits_ = {properties.limits.minUniformBufferOffsetAlignment, properties.limits.maxUniformBufferRange};
    owner->storageViewLimits_ = {properties.limits.minStorageBufferOffsetAlignment, properties.limits.maxStorageBufferRange};
    owner->maxBoundDescriptorSets_ = properties.limits.maxBoundDescriptorSets;
    owner->maxPushConstantSize_ = properties.limits.maxPushConstantsSize;

    return owner;
}

VulkanDevice::VulkanDevice(IVulkanDeviceApi& api, IVulkanCommandApi& commandApi, IVulkanPipelineApi& pipelineApi,
    VkDevice device, VkQueue graphicsQueue, VkQueue presentQueue)
    : api_(api),
      commandApi_(commandApi),
      pipelineApi_(pipelineApi),
      device_(device),
      graphicsQueue_(graphicsQueue),
      presentQueue_(presentQueue),
      alive_(std::make_shared<std::atomic<bool>>(true)),
      swapchainImages_(std::make_shared<VulkanSwapchainImages>()) {}

VulkanDevice::~VulkanDevice() {
    if (device_ != VK_NULL_HANDLE) {
        {
            const std::lock_guard<std::mutex> lock(*queueMutex_);
            alive_->store(false);
            api_.DeviceWaitIdle(device_);
        }
        for (auto* queue : uploadQueues_) {
            queue->Close();
        }
        uploadQueues_.clear();
        commandPool_.reset();
        if (descriptors_) {
            descriptors_->Close();
        }
        if (textures_) {
            textures_->Close();
        }
        if (buffers_) {
            buffers_->Close();
        }
        allocator_.reset();
        if (samplers_) {
            samplers_->Close();
        }
        if (bindingLayouts_) {
            bindingLayouts_->Close();
        }
        api_.DestroyDevice(device_);
        device_ = VK_NULL_HANDLE;
    }
}

std::unique_ptr<VulkanQueue> VulkanDevice::CreateVulkanGraphicsQueue() {
    return std::make_unique<VulkanQueue>(alive_, queueMutex_, api_, commandApi_, graphicsQueue_, swapchainImages_.get());
}

sparrow::Result<std::unique_ptr<sparrow::rhi::IQueue>> VulkanDevice::CreateGraphicsQueue() {
    return std::unique_ptr<sparrow::rhi::IQueue>(CreateVulkanGraphicsQueue().release());
}

std::unique_ptr<VulkanQueue> VulkanDevice::CreateVulkanPresentQueue() {
    return std::make_unique<VulkanQueue>(alive_, queueMutex_, api_, commandApi_, presentQueue_, swapchainImages_.get());
}

Result<std::unique_ptr<rhi::IQueue>> VulkanDevice::CreatePresentQueue() {
    return std::unique_ptr<rhi::IQueue>(CreateVulkanPresentQueue());
}

sparrow::Result<std::unique_ptr<sparrow::rhi::ICommandList>> VulkanDevice::CreateCommandList() {
    auto list = AllocateCommandList(*commandPool_);
    if (!list) {
        return list.ErrorValue();
    }
    return std::unique_ptr<rhi::ICommandList>(std::move(list).Value());
}

Result<std::unique_ptr<VulkanCommandList>> VulkanDevice::AllocateCommandList(VulkanCommandPool& pool) {
    VkCommandBufferAllocateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    info.commandPool = pool.Handle();
    info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    info.commandBufferCount = 1;

    VkCommandBuffer buffer = VK_NULL_HANDLE;
    const VkResult result = commandApi_.AllocateCommandBuffers(device_, &info, &buffer);
    if (result != VK_SUCCESS) {
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "vkAllocateCommandBuffers failed"}.WithContext("vkAllocateCommandBuffers");
    }
    return std::make_unique<VulkanCommandList>(
        commandApi_, api_, device_, pool, buffer, textures_.get(), maxColorAttachments_, descriptors_.get(),
        buffers_.get(), swapchainImages_.get());
}

Result<std::unique_ptr<rhi::IUploadQueue>> VulkanDevice::CreateUploadQueue() {
    auto pool = VulkanCommandPool::Create(commandApi_, device_, graphicsFamily_);
    if (!pool) {
        return pool.ErrorValue();
    }
    auto queue = std::make_unique<VulkanUploadQueue>(*this, std::move(pool).Value());
    uploadQueues_.insert(queue.get());
    return std::unique_ptr<rhi::IUploadQueue>(std::move(queue));
}

sparrow::Result<std::unique_ptr<sparrow::rhi::IFence>> VulkanDevice::CreateFence() {
    VkFenceCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;

    VkFence fence = VK_NULL_HANDLE;
    const VkResult result = commandApi_.CreateFence(device_, &info, &fence);
    if (result != VK_SUCCESS) {
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "vkCreateFence failed"}.WithContext("vkCreateFence");
    }
    return std::unique_ptr<sparrow::rhi::IFence>(new VulkanFence(commandApi_, device_, fence));
}

sparrow::Result<std::unique_ptr<sparrow::rhi::ISemaphore>> VulkanDevice::CreateBinarySemaphore() {
    VkSemaphoreCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    VkSemaphore semaphore = VK_NULL_HANDLE;
    const VkResult result = commandApi_.CreateBinarySemaphore(device_, &info, &semaphore);
    if (result != VK_SUCCESS) {
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "vkCreateSemaphore failed"}.WithContext("vkCreateSemaphore");
    }
    return std::unique_ptr<sparrow::rhi::ISemaphore>(new VulkanSemaphore(commandApi_, device_, semaphore));
}

sparrow::Result<std::unique_ptr<sparrow::rhi::IBuffer>> VulkanDevice::CreateBuffer(const sparrow::rhi::BufferDesc& desc) {
    auto validation = sparrow::rhi::ValidateBufferDesc(desc);
    if (!validation) {
        return validation.ErrorValue();
    }
    auto buffer = VulkanBuffer::Create(desc, buffers_);
    if (!buffer) {
        return buffer.ErrorValue();
    }
    return std::unique_ptr<sparrow::rhi::IBuffer>(std::move(buffer).Value());
}

Result<std::unique_ptr<rhi::ITexture>> VulkanDevice::CreateTexture(const rhi::TextureDesc& desc) {
    return textures_->CreateTexture(textures_, desc);
}

Result<std::unique_ptr<rhi::ITextureView>> VulkanDevice::CreateTextureView(
    const rhi::ITexture& texture, const rhi::TextureViewDesc& desc) {
    return textures_->CreateView(texture, desc);
}

Result<std::unique_ptr<rhi::ISampler>> VulkanDevice::CreateSampler(const rhi::SamplerDesc& desc) {
    return VulkanSampler::Create(samplers_, desc);
}

Result<std::unique_ptr<rhi::IBindingLayout>> VulkanDevice::CreateBindingLayout(const rhi::BindingLayoutDesc& desc) {
    return VulkanBindingLayout::Create(bindingLayouts_, desc);
}

Result<std::unique_ptr<rhi::IResourceBindingSet>> VulkanDevice::CreateResourceBindingSet(const rhi::ResourceBindingSetDesc& desc) {
    return VulkanResourceBindingSet::Create(descriptors_, bindingLayouts_.get(), samplers_.get(),
        constantViewLimits_, storageViewLimits_, desc);
}

Result<std::unique_ptr<rhi::IResourceView>> VulkanDevice::CreateResourceView(
    const rhi::ITextureView& view, rhi::ResourceViewType type) {
    const auto* owned = dynamic_cast<const VulkanTextureView*>(&view);
    if (owned == nullptr || !owned->BelongsTo(textures_.get())) {
        return Error{ErrorCode::InvalidHandle, "image view is invalid or from another device"}.WithContext("CreateResourceView");
    }
    if (auto result = rhi::ValidateTextureResourceView(view, type); !result) {
        return result.ErrorValue();
    }
    return std::unique_ptr<rhi::IResourceView>(
        std::make_unique<VulkanResourceView>(bindingLayouts_, type, owned->RetainStorage(), owned->Handle()));
}

Result<std::unique_ptr<rhi::IResourceView>> VulkanDevice::CreateResourceView(
    const rhi::IBuffer& buffer, const rhi::BufferViewDesc& desc) {
    const auto* owned = dynamic_cast<const VulkanBuffer*>(&buffer);
    if (owned == nullptr || !owned->BelongsTo(buffers_.get())) {
        return Error{ErrorCode::InvalidHandle, "buffer is invalid or from another device"}.WithContext("CreateResourceView");
    }
    const auto limits = desc.type == rhi::ResourceViewType::ConstantBuffer ? constantViewLimits_ : storageViewLimits_;
    if (auto result = rhi::ValidateBufferResourceView(buffer, desc, limits); !result) {
        return result.ErrorValue();
    }
    return std::unique_ptr<rhi::IResourceView>(std::make_unique<VulkanResourceView>(
        bindingLayouts_, desc, owned->RetainAllocation(), owned->Handle(), owned->Size()));
}

sparrow::Result<std::unique_ptr<sparrow::rhi::IShaderModule>> VulkanDevice::CreateShaderModule(const sparrow::rhi::ShaderModuleDesc& desc) {
    auto validation = sparrow::rhi::ValidateShaderModule(desc);
    if (!validation) {
        return validation.ErrorValue();
    }
    auto module = VulkanShaderModule::Create(pipelineApi_, device_, desc);
    if (!module) {
        return module.ErrorValue();
    }
    return std::unique_ptr<sparrow::rhi::IShaderModule>(std::move(module).Value());
}

sparrow::Result<std::unique_ptr<sparrow::rhi::IGraphicsPipeline>> VulkanDevice::CreateGraphicsPipeline(const sparrow::rhi::GraphicsPipelineDesc& desc) {
    auto validation = sparrow::rhi::ValidateGraphicsPipeline(desc);
    if (!validation) {
        return validation.ErrorValue();
    }
    if (desc.colorFormats.size() > maxColorAttachments_) {
        return Error{ErrorCode::InvalidPipelineDescription, "color attachment count exceeds the device limit"}
            .WithContext("CreateGraphicsPipeline");
    }
    if (desc.setLayouts.size() > maxBoundDescriptorSets_) {
        return Error{ErrorCode::InvalidPipelineDescription, "descriptor set count exceeds the device limit"}
            .WithContext("CreateGraphicsPipeline");
    }
    if (auto result = rhi::ValidatePushConstantRanges(desc.pushConstants, maxPushConstantSize_); !result) {
        return result.ErrorValue();
    }
    auto pipeline = VulkanPipeline::Create(pipelineApi_, device_, desc, bindingLayouts_.get());
    if (!pipeline) {
        return pipeline.ErrorValue();
    }
    return std::unique_ptr<sparrow::rhi::IGraphicsPipeline>(std::move(pipeline).Value());
}

}  // namespace sparrow::vulkan
