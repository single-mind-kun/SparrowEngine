#include "VulkanCommandList.h"
#include "VulkanResourceBinding.h"
#include "VulkanTexture.h"

#include <algorithm>
#include <string>
#include <utility>

namespace sparrow::vulkan {
namespace {

VkRenderingAttachmentInfo MakeAttachment(VkImageView view, VkImageLayout layout, rhi::AttachmentLoadOp load,
    rhi::AttachmentStoreOp store) {
    VkRenderingAttachmentInfo info{};
    info.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    info.imageView = view;
    info.imageLayout = layout;
    switch (load) {
        case rhi::AttachmentLoadOp::Load: info.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD; break;
        case rhi::AttachmentLoadOp::Clear: info.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; break;
        case rhi::AttachmentLoadOp::Discard: info.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; break;
    }
    info.storeOp = store == rhi::AttachmentStoreOp::Store ? VK_ATTACHMENT_STORE_OP_STORE : VK_ATTACHMENT_STORE_OP_DONT_CARE;
    return info;
}

}  // namespace

sparrow::Result<std::unique_ptr<VulkanCommandPool>> VulkanCommandPool::Create(IVulkanCommandApi& api, VkDevice device, std::uint32_t graphicsFamily) {
    VkCommandPoolCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    info.queueFamilyIndex = graphicsFamily;
    info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;

    VkCommandPool pool = VK_NULL_HANDLE;
    const VkResult result = api.CreateCommandPool(device, &info, &pool);
    if (result != VK_SUCCESS) {
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "vkCreateCommandPool failed: " + std::to_string(result)}
            .WithContext("vkCreateCommandPool");
    }
    return std::unique_ptr<VulkanCommandPool>(new VulkanCommandPool(api, device, pool));
}

VulkanCommandPool::VulkanCommandPool(IVulkanCommandApi& api, VkDevice device, VkCommandPool pool)
    : api_(api), device_(device), pool_(pool) {}

VulkanCommandPool::~VulkanCommandPool() {
    if (pool_ != VK_NULL_HANDLE) {
        api_.DestroyCommandPool(device_, pool_);
        pool_ = VK_NULL_HANDLE;
    }
}

VulkanCommandList::VulkanCommandList(IVulkanCommandApi& api, IVulkanDeviceApi& deviceApi, VkDevice device,
    VulkanCommandPool& pool, VkCommandBuffer buffer, const VulkanTextureContext* textures,
    std::uint32_t maxColorAttachments, const VulkanDescriptorContext* descriptors)
    : api_(api), deviceApi_(deviceApi), device_(device), pool_(pool), buffer_(buffer), textures_(textures),
      maxColorAttachments_(maxColorAttachments), descriptors_(descriptors) {}

VulkanCommandList::~VulkanCommandList() {
    if (buffer_ != VK_NULL_HANDLE) {
        if (State() == rhi::CommandListState::Pending) {
            deviceApi_.DeviceWaitIdle(device_);
        }
        api_.FreeCommandBuffers(device_, pool_.Handle(), 1, &buffer_);
        buffer_ = VK_NULL_HANDLE;
    }
}

sparrow::Result<void> VulkanCommandList::Reset() {
    if (State() == sparrow::rhi::CommandListState::Recording || State() == sparrow::rhi::CommandListState::Pending) {
        return sparrow::Error{sparrow::ErrorCode::InvalidState, "cannot reset a recording or pending command list"}.WithContext("VulkanCommandList::Reset");
    }
    const VkResult result = api_.ResetCommandBuffer(buffer_, 0);
    if (result != VK_SUCCESS) {
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "vkResetCommandBuffer failed: " + std::to_string(result)}.WithContext("vkResetCommandBuffer");
    }
    *state_ = sparrow::rhi::CommandListState::Initial;
    boundFormats_.reset();
    activeLayout_ = VK_NULL_HANDLE;
    setLayouts_.clear();
    setsBound_.clear();
    retainedSets_.clear();
    return {};
}

sparrow::Result<void> VulkanCommandList::Begin() {
    if (State() != sparrow::rhi::CommandListState::Initial) {
        return sparrow::Error{sparrow::ErrorCode::InvalidState, "command list is not in initial state"}.WithContext("VulkanCommandList::Begin");
    }
    VkCommandBufferBeginInfo info{};
    info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    const VkResult result = api_.BeginCommandBuffer(buffer_, &info);
    if (result != VK_SUCCESS) {
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "vkBeginCommandBuffer failed: " + std::to_string(result)}.WithContext("vkBeginCommandBuffer");
    }
    *state_ = sparrow::rhi::CommandListState::Recording;
    return {};
}

sparrow::Result<void> VulkanCommandList::End() {
    if (State() != sparrow::rhi::CommandListState::Recording || insideRendering_) {
        return sparrow::Error{sparrow::ErrorCode::InvalidState, "not recording or still rendering"}.WithContext("VulkanCommandList::End");
    }
    const VkResult result = api_.EndCommandBuffer(buffer_);
    if (result != VK_SUCCESS) {
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "vkEndCommandBuffer failed: " + std::to_string(result)}.WithContext("vkEndCommandBuffer");
    }
    *state_ = sparrow::rhi::CommandListState::Executable;
    return {};
}

sparrow::rhi::CommandListState VulkanCommandList::State() const {
    return *state_;
}

void VulkanCommandList::MarkPending() {
    *state_ = sparrow::rhi::CommandListState::Pending;
}

sparrow::Result<void> VulkanCommandList::BeginRendering(const sparrow::rhi::RenderingTarget& target) {
    if (State() != sparrow::rhi::CommandListState::Recording || insideRendering_) {
        return sparrow::Error{sparrow::ErrorCode::InvalidState, "not recording or already rendering"}.WithContext("VulkanCommandList::BeginRendering");
    }

    VkRenderingAttachmentInfo color{};
    color.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    color.imageView = static_cast<VkImageView>(target.colorView);
    color.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    for (int i = 0; i < 4; ++i) {
        color.clearValue.color.float32[i] = target.clearColor[i];
    }

    VkRenderingInfo info{};
    info.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
    info.renderArea = VkRect2D{0, 0, target.extent.width, target.extent.height};
    info.layerCount = 1;
    info.colorAttachmentCount = 1;
    info.pColorAttachments = &color;

    RecordRendering(info);
    return {};
}

Result<void> VulkanCommandList::BeginRendering(const rhi::RenderingDesc& desc) {
    if (State() != rhi::CommandListState::Recording || insideRendering_) {
        return Error{ErrorCode::InvalidState, "not recording or already rendering"}.WithContext("VulkanCommandList::BeginRendering");
    }
    if (desc.colors.size() > maxColorAttachments_) {
        return Error{ErrorCode::InvalidArgument, "color attachment count exceeds the device limit"}.WithContext("BeginRendering");
    }
    auto formats = rhi::ValidateRenderingDesc(desc);
    if (!formats) {
        return formats.ErrorValue();
    }

    std::vector<VkRenderingAttachmentInfo> colors;
    colors.reserve(desc.colors.size());
    for (const auto& color : desc.colors) {
        const auto* view = dynamic_cast<const VulkanTextureView*>(color.view);
        if (view == nullptr || !view->BelongsTo(textures_)) {
            return Error{ErrorCode::InvalidHandle, "foreign color attachment"}.WithContext("BeginRendering");
        }
        auto attachment = MakeAttachment(view->Handle(), VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, color.load, color.store);
        std::copy(color.clear.begin(), color.clear.end(), attachment.clearValue.color.float32);
        colors.push_back(attachment);
    }

    VkRenderingAttachmentInfo depth{};
    if (desc.depth) {
        const auto* view = dynamic_cast<const VulkanTextureView*>(desc.depth->view);
        if (view == nullptr || !view->BelongsTo(textures_)) {
            return Error{ErrorCode::InvalidHandle, "foreign depth attachment"}.WithContext("BeginRendering");
        }
        depth = MakeAttachment(view->Handle(), VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
            desc.depth->load, desc.depth->store);
        depth.clearValue.depthStencil.depth = desc.depth->clear;
    }

    VkRenderingInfo info{};
    info.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
    info.renderArea = VkRect2D{0, 0, desc.extent.width, desc.extent.height};
    info.layerCount = 1;
    info.colorAttachmentCount = static_cast<std::uint32_t>(colors.size());
    info.pColorAttachments = colors.data();
    info.pDepthAttachment = desc.depth ? &depth : nullptr;
    activeFormats_ = std::move(formats).Value();
    RecordRendering(info);
    return {};
}

void VulkanCommandList::RecordRendering(const VkRenderingInfo& info) {
    api_.CmdBeginRendering(buffer_, &info);
    const auto extent = info.renderArea.extent;
    const VkViewport viewport{0.0f, 0.0f, static_cast<float>(extent.width), static_cast<float>(extent.height), 0.0f, 1.0f};
    api_.CmdSetViewport(buffer_, 0, 1, &viewport);
    api_.CmdSetScissor(buffer_, 0, 1, &info.renderArea);
    insideRendering_ = true;
}

sparrow::Result<void> VulkanCommandList::EndRendering() {
    if (State() != sparrow::rhi::CommandListState::Recording || !insideRendering_) {
        return sparrow::Error{sparrow::ErrorCode::InvalidState, "not rendering"}.WithContext("VulkanCommandList::EndRendering");
    }
    api_.CmdEndRendering(buffer_);
    insideRendering_ = false;
    activeFormats_.reset();
    return {};
}

sparrow::Result<void> VulkanCommandList::BindPipeline(const sparrow::rhi::IGraphicsPipeline* pipeline) {
    if (State() != sparrow::rhi::CommandListState::Recording) {
        return sparrow::Error{sparrow::ErrorCode::InvalidState, "not recording"}.WithContext("VulkanCommandList::BindPipeline");
    }
    const auto* vulkanPipeline = dynamic_cast<const VulkanPipeline*>(pipeline);
    if (vulkanPipeline == nullptr || vulkanPipeline->Device() != device_) {
        return Error{ErrorCode::InvalidHandle, "foreign graphics pipeline"}.WithContext("VulkanCommandList::BindPipeline");
    }
    if (activeFormats_ && *activeFormats_ != pipeline->Formats()) {
        return Error{ErrorCode::InvalidPipelineDescription, "pipeline attachment formats do not match"}
            .WithContext("VulkanCommandList::BindPipeline");
    }
    boundFormats_ = pipeline->Formats();
    activeLayout_ = vulkanPipeline->LayoutHandle();
    setLayouts_.clear();
    setsBound_.clear();
    for (std::size_t i = 0; const auto* layout = pipeline->SetLayout(i); ++i) {
        setLayouts_.push_back(*layout);
        setsBound_.push_back(layout->slots.empty());
    }
    api_.CmdBindPipeline(buffer_, VK_PIPELINE_BIND_POINT_GRAPHICS, vulkanPipeline->Handle());
    return {};
}

Result<void> VulkanCommandList::BindResourceSet(std::uint32_t index, const rhi::IResourceBindingSet& set,
    const std::vector<std::uint32_t>& offsets) {
    if (State() != rhi::CommandListState::Recording || activeLayout_ == VK_NULL_HANDLE) {
        return Error{ErrorCode::InvalidState, "resource binding requires a recording list with a pipeline"}.WithContext("BindResourceSet");
    }
    const auto* owned = dynamic_cast<const VulkanResourceBindingSet*>(&set);
    if (owned == nullptr || owned->Storage()->owner.get() != descriptors_) {
        return Error{ErrorCode::InvalidHandle, "foreign resource set"}.WithContext("BindResourceSet");
    }
    if (index >= setLayouts_.size() || !(setLayouts_[index] == set.Layout())) {
        return Error{ErrorCode::InvalidArgument, "resource set does not match the pipeline layout"}.WithContext("BindResourceSet");
    }
    const auto& storage = owned->Storage();
    if (auto result = rhi::ValidateDynamicOffsets(storage->dynamicBindings, offsets); !result) {
        return result.ErrorValue();
    }
    retainedSets_.push_back(storage);
    setsBound_[index] = true;
    api_.CmdBindDescriptorSet(buffer_, activeLayout_, index, storage->native,
        static_cast<std::uint32_t>(offsets.size()), offsets.data());
    return {};
}

sparrow::Result<void> VulkanCommandList::BindVertexBuffer(std::uint32_t binding, const sparrow::rhi::IBuffer* buffer, std::uint64_t offset) {
    if (State() != sparrow::rhi::CommandListState::Recording) {
        return sparrow::Error{sparrow::ErrorCode::InvalidState, "not recording"}.WithContext("VulkanCommandList::BindVertexBuffer");
    }
    const auto* vulkanBuffer = static_cast<const VulkanBuffer*>(buffer);
    VkBuffer handles[] = {vulkanBuffer->Handle()};
    VkDeviceSize offsets[] = {offset};
    api_.CmdBindVertexBuffers(buffer_, binding, 1, handles, offsets);
    return {};
}

sparrow::Result<void> VulkanCommandList::Draw(std::uint32_t vertexCount, std::uint32_t instanceCount, std::uint32_t firstVertex, std::uint32_t firstInstance) {
    if (State() != sparrow::rhi::CommandListState::Recording || !insideRendering_) {
        return sparrow::Error{sparrow::ErrorCode::InvalidState, "draw outside rendering"}.WithContext("VulkanCommandList::Draw");
    }
    if (activeFormats_ && (!boundFormats_ || *activeFormats_ != *boundFormats_)) {
        return Error{ErrorCode::InvalidPipelineDescription, "draw requires a pipeline with matching attachment formats"}
            .WithContext("VulkanCommandList::Draw");
    }
    if (std::find(setsBound_.begin(), setsBound_.end(), false) != setsBound_.end()) {
        return Error{ErrorCode::InvalidState, "draw is missing resource sets"}.WithContext("Draw");
    }
    api_.CmdDraw(buffer_, vertexCount, instanceCount, firstVertex, firstInstance);
    return {};
}

sparrow::Result<void> VulkanCommandList::TransitionColorAttachment(void* image, bool toRender) {
    if (State() != sparrow::rhi::CommandListState::Recording) {
        return sparrow::Error{sparrow::ErrorCode::InvalidState, "not recording"}.WithContext("VulkanCommandList::TransitionColorAttachment");
    }
    VkImageMemoryBarrier barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = static_cast<VkImage>(image);
    barrier.subresourceRange = VkImageSubresourceRange{VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    if (toRender) {
        barrier.srcAccessMask = 0;
        barrier.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        barrier.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        api_.CmdPipelineBarrier(buffer_, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, 0, 0, nullptr, 0, nullptr, 1, &barrier);
    } else {
        barrier.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        barrier.dstAccessMask = 0;
        barrier.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        barrier.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        api_.CmdPipelineBarrier(buffer_, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0, 0, nullptr, 0, nullptr, 1, &barrier);
    }
    return {};
}

}  // namespace sparrow::vulkan
