#pragma once

#include <Sparrow/RHI/ResourceView.h>

#include <memory>
#include <optional>
#include <utility>
#include <variant>

namespace sparrow::vulkan {

struct VulkanBufferAllocation;
struct VulkanTextureViewStorage;

class VulkanResourceView final : public rhi::IResourceView {
public:
    VulkanResourceView(rhi::ResourceViewType type, std::shared_ptr<const VulkanTextureViewStorage> storage)
        : type_(type), source_(std::move(storage)) {}

    VulkanResourceView(const rhi::BufferViewDesc& desc, std::shared_ptr<const VulkanBufferAllocation> allocation)
        : type_(desc.type), source_(std::move(allocation)), range_(desc) {}

    rhi::ResourceViewType Type() const override { return type_; }
    std::optional<rhi::BufferViewDesc> BufferRange() const override { return range_; }

private:
    rhi::ResourceViewType type_;
    std::variant<std::shared_ptr<const VulkanTextureViewStorage>, std::shared_ptr<const VulkanBufferAllocation>> source_;
    std::optional<rhi::BufferViewDesc> range_;
};

}  // namespace sparrow::vulkan
