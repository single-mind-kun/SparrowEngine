#include "VulkanCommandList.h"

#include "VulkanSwapchain.h"
#include "VulkanTexture.h"

namespace sparrow::vulkan {
namespace {

using rhi::ResourceState;

struct NativeState {
    VkPipelineStageFlags2 stage = VK_PIPELINE_STAGE_2_NONE;
    VkAccessFlags2 access = VK_ACCESS_2_NONE;
    VkImageLayout layout = VK_IMAGE_LAYOUT_UNDEFINED;
};

NativeState MapState(ResourceState state) {
    switch (state) {
        case ResourceState::Undefined: return {};
        case ResourceState::CopySrc:
            return {VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL};
        case ResourceState::CopyDst:
            return {VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL};
        case ResourceState::VertexRead:
            return {VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT, VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT};
        case ResourceState::ConstantRead:
            return {VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_UNIFORM_READ_BIT};
        case ResourceState::ShaderRead:
            return {VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_SHADER_READ_BIT, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
        case ResourceState::StorageReadWrite:
            return {VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_SHADER_WRITE_BIT, VK_IMAGE_LAYOUT_GENERAL};
        case ResourceState::ColorAttachment:
            return {VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
        case ResourceState::DepthAttachment:
            return {VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
        case ResourceState::Present:
            return {VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR};
    }
    return {};
}

template <typename Barrier>
void SetAccess(Barrier& barrier, const NativeState& before, const NativeState& after) {
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.srcStageMask = before.stage;
    barrier.srcAccessMask = before.access;
    barrier.dstStageMask = after.stage;
    barrier.dstAccessMask = after.access;
}

VkImageMemoryBarrier2 ImageBarrier(VkImage image, VkImageSubresourceRange range, ResourceState before, ResourceState after) {
    VkImageMemoryBarrier2 barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
    const auto source = MapState(before);
    const auto destination = MapState(after);
    SetAccess(barrier, source, destination);
    barrier.oldLayout = source.layout;
    barrier.newLayout = destination.layout;
    barrier.image = image;
    barrier.subresourceRange = range;
    return barrier;
}

}  // namespace

Result<void> VulkanCommandList::Barrier(const rhi::ResourceBarrierBatch& batch) {
    if (State() != rhi::CommandListState::Recording || insideRendering_) {
        return Error{ErrorCode::InvalidState, "resource barriers require recording outside rendering"}.WithContext("Barrier");
    }
    rhi::detail::ResourceStateChanges next;
    std::vector<VkBufferMemoryBarrier2> buffers;
    std::vector<VkImageMemoryBarrier2> images;
    buffers.reserve(batch.buffers.size());
    images.reserve(batch.textures.size() + batch.swapchainImages.size());

    for (const auto& request : batch.buffers) {
        const auto* buffer = dynamic_cast<const VulkanBuffer*>(request.buffer);
        if (buffer == nullptr || !buffer->BelongsTo(buffers_)) {
            return Error{ErrorCode::InvalidHandle, "buffer barrier uses a foreign or closed buffer"}.WithContext("Barrier");
        }
        if (auto valid = rhi::detail::ValidateBarrier(request); !valid) {
            return valid.ErrorValue();
        }
        if (auto added = next.Add(buffer->TrackingState(), request.before, request.after); !added) {
            return added.ErrorValue();
        }
        VkBufferMemoryBarrier2 barrier{};
        barrier.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2;
        SetAccess(barrier, MapState(request.before), MapState(request.after));
        barrier.buffer = buffer->Handle();
        barrier.size = VK_WHOLE_SIZE;
        buffers.push_back(barrier);
    }

    for (const auto& request : batch.textures) {
        const auto* texture = dynamic_cast<const VulkanTexture*>(request.texture);
        if (texture == nullptr || !texture->BelongsTo(textures_)) {
            return Error{ErrorCode::InvalidHandle, "texture barrier uses a foreign or closed texture"}.WithContext("Barrier");
        }
        if (auto valid = rhi::detail::ValidateBarrier(request); !valid) {
            return valid.ErrorValue();
        }
        const auto& range = request.range;
        for (std::uint32_t layer = range.firstLayer; layer < range.firstLayer + range.layerCount; ++layer) {
            for (std::uint32_t mip = range.firstMip; mip < range.firstMip + range.mipCount; ++mip) {
                if (auto added = next.Add(texture->TrackingState(mip, layer), request.before, request.after); !added) {
                    return added.ErrorValue();
                }
            }
        }
        const VkImageAspectFlags aspect = texture->Description().format == rhi::TextureFormat::D32Float
            ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT;
        images.push_back(ImageBarrier(texture->Handle(), {aspect, range.firstMip, range.mipCount, range.firstLayer, range.layerCount},
            request.before, request.after));
    }

    for (const auto& request : batch.swapchainImages) {
        const auto image = std::dynamic_pointer_cast<const VulkanSwapchainImage>(request.image);
        if (!image || image->owner != swapchainImages_) {
            return Error{ErrorCode::InvalidHandle, "swapchain barrier uses a foreign image"}.WithContext("Barrier");
        }
        if (auto valid = rhi::detail::ValidateBarrier(request); !valid) {
            return valid.ErrorValue();
        }
        if (auto added = next.Add({image, &image->state}, request.before, request.after); !added) {
            return added.ErrorValue();
        }
        images.push_back(ImageBarrier(image->handle, {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}, request.before, request.after));
    }

    if (auto applied = stateChanges_.Append(next, false); !applied) {
        return applied.ErrorValue();
    }
    if (!buffers.empty() || !images.empty()) {
        VkDependencyInfo dependency{};
        dependency.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
        dependency.bufferMemoryBarrierCount = static_cast<std::uint32_t>(buffers.size());
        dependency.pBufferMemoryBarriers = buffers.data();
        dependency.imageMemoryBarrierCount = static_cast<std::uint32_t>(images.size());
        dependency.pImageMemoryBarriers = images.data();
        api_.CmdPipelineBarrier2(buffer_, dependency);
    }
    return {};
}

Result<void> VulkanCommandList::TransitionColorAttachment(void* image, bool toRender) {
    const auto resource = swapchainImages_->Find(static_cast<VkImage>(image));
    if (!resource) {
        return Error{ErrorCode::InvalidHandle, "unrecognized swapchain image"}.WithContext("TransitionColorAttachment");
    }
    const auto before = toRender ? stateChanges_.Current(resource->state) : ResourceState::ColorAttachment;
    const auto after = toRender ? ResourceState::ColorAttachment : ResourceState::Present;
    return Barrier({{}, {}, {{resource, before, after}}});
}

}  // namespace sparrow::vulkan
