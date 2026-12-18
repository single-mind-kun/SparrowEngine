#pragma once

#include "VulkanPipelineApi.h"

#include <Sparrow/RHI/BindingLayout.h>

#include <memory>
#include <mutex>
#include <unordered_set>
#include <utility>

namespace sparrow::vulkan {

VkShaderStageFlags ToVkVisibility(rhi::ShaderVisibility visibility);
VkDescriptorType ToVkDescriptorType(const rhi::BindingSlotDesc& slot);

class VulkanBindingLayoutContext;

struct VulkanBindingLayoutStorage {
    VulkanBindingLayoutStorage(std::shared_ptr<VulkanBindingLayoutContext> owner, rhi::BindingLayoutDesc desc);
    ~VulkanBindingLayoutStorage();
    void DestroyNative();

    std::shared_ptr<VulkanBindingLayoutContext> owner;
    rhi::BindingLayoutDesc desc;
    VkDescriptorSetLayout layout = VK_NULL_HANDLE;
};

class VulkanBindingLayoutContext {
public:
    VulkanBindingLayoutContext(IVulkanPipelineApi& api, VkDevice device) : api_(api), device_(device) {}
    void Close();

private:
    friend class VulkanBindingLayout;
    friend struct VulkanBindingLayoutStorage;

    IVulkanPipelineApi& api_;
    VkDevice device_;
    std::mutex mutex_;
    std::unordered_set<VulkanBindingLayoutStorage*> layouts_;
};

class VulkanBindingLayout final : public rhi::IBindingLayout {
public:
    static Result<std::unique_ptr<rhi::IBindingLayout>> Create(const std::shared_ptr<VulkanBindingLayoutContext>& owner,
        const rhi::BindingLayoutDesc& desc);

    const rhi::BindingLayoutDesc& Description() const override { return storage_->desc; }
    bool BelongsTo(const VulkanBindingLayoutContext* owner) const;
    std::shared_ptr<const VulkanBindingLayoutStorage> RetainStorage() const { return storage_; }

private:
    explicit VulkanBindingLayout(std::shared_ptr<VulkanBindingLayoutStorage> storage) : storage_(std::move(storage)) {}
    std::shared_ptr<VulkanBindingLayoutStorage> storage_;
};

}  // namespace sparrow::vulkan
