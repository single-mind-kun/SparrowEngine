#pragma once

#include <Sparrow/RHI/ResourceView.h>
#include <vulkan/vulkan.h>

#include <memory>
#include <optional>
#include <utility>
#include <variant>

namespace sparrow::vulkan {

struct VulkanBufferAllocation;
struct VulkanTextureViewStorage;
class VulkanBindingLayoutContext;

class VulkanResourceView final : public rhi::IResourceView {
public:
    VulkanResourceView(std::shared_ptr<const VulkanBindingLayoutContext> owner, rhi::ResourceViewType type,
        std::shared_ptr<const VulkanTextureViewStorage> storage, VkImageView view)
        : owner_(std::move(owner)), type_(type), source_(std::move(storage)), imageView_(view) {}

    VulkanResourceView(std::shared_ptr<const VulkanBindingLayoutContext> owner, const rhi::BufferViewDesc& desc,
        std::shared_ptr<const VulkanBufferAllocation> allocation, VkBuffer buffer, std::uint64_t size)
        : owner_(std::move(owner)), type_(desc.type), source_(std::move(allocation)), range_(desc), buffer_(buffer), bufferSize_(size) {}

    rhi::ResourceViewType Type() const override { return type_; }
    std::optional<rhi::BufferViewDesc> BufferRange() const override { return range_; }
    bool BelongsTo(const VulkanBindingLayoutContext* owner) const { return owner_.get() == owner; }
    VkBuffer Buffer() const { return buffer_; }
    std::uint64_t BufferSize() const { return bufferSize_; }
    VkImageView ImageView() const { return imageView_; }
    std::shared_ptr<const void> RetainStorage() const {
        return std::visit([](const auto& source) -> std::shared_ptr<const void> { return source; }, source_);
    }

private:
    std::shared_ptr<const VulkanBindingLayoutContext> owner_;
    rhi::ResourceViewType type_;
    std::variant<std::shared_ptr<const VulkanTextureViewStorage>, std::shared_ptr<const VulkanBufferAllocation>> source_;
    std::optional<rhi::BufferViewDesc> range_;
    VkBuffer buffer_ = VK_NULL_HANDLE;
    std::uint64_t bufferSize_ = 0;
    VkImageView imageView_ = VK_NULL_HANDLE;
};

}  // namespace sparrow::vulkan
