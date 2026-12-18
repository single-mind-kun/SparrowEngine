#include "VulkanUploadQueue.h"

#include "VulkanDevice.h"

#include <cstring>
#include <utility>

namespace sparrow::vulkan {

struct VulkanUploadQueue::Copy {
    std::unique_ptr<VulkanBuffer> buffer;
    std::unique_ptr<VulkanTexture> texture;
    VkBufferCopy bufferRegion{};
    VkBufferImageCopy imageRegion{};
    rhi::TextureUsage finalUsage = rhi::TextureUsage::None;
};

struct VulkanUploadQueue::InFlight {
    std::vector<Copy> targets;
    std::unique_ptr<rhi::IBuffer> staging;
    std::unique_ptr<VulkanCommandList> command;
    std::unique_ptr<rhi::IFence> fence;
};

VulkanUploadQueue::VulkanUploadQueue(VulkanDevice& device, std::unique_ptr<VulkanCommandPool> pool)
    : device_(&device), pool_(std::move(pool)) {}

VulkanUploadQueue::~VulkanUploadQueue() {
    if (device_ != nullptr) {
        device_->uploadQueues_.erase(this);
        Close();
    }
}

void VulkanUploadQueue::Close() {
    // The fence is destroyed before the in-flight command and staging allocation.
    active_.reset();
    pool_.reset();
    pending_.clear();
    std::vector<std::byte>().swap(bytes_);
    device_ = nullptr;
}

Result<std::size_t> VulkanUploadQueue::Append(Copy copy, std::size_t size) {
    const auto offset = bytes_.size();
    if (size > bytes_.max_size() - offset) {
        return Error{ErrorCode::OutOfRange, "upload batch exceeds staging capacity"};
    }
    // All uploaded buffer ranges and tightly packed texture rows are four-byte aligned.
    copy.bufferRegion.srcOffset = offset;
    copy.imageRegion.bufferOffset = offset;
    pending_.push_back(std::move(copy));
    try {
        bytes_.resize(offset + size);
    } catch (...) {
        pending_.pop_back();
        throw;
    }
    return offset;
}

Result<void> VulkanUploadQueue::EnqueueBuffer(const rhi::IBuffer& target, std::uint64_t offset,
    const std::byte* data, std::size_t size) {
    const auto* buffer = dynamic_cast<const VulkanBuffer*>(&target);
    if (device_ == nullptr || buffer == nullptr || !buffer->BelongsTo(device_->buffers_.get())) {
        return Error{ErrorCode::InvalidHandle, "foreign or closed buffer upload target"};
    }
    if (auto valid = rhi::ValidateBufferUpload(target, offset, data, size); !valid) {
        return valid.ErrorValue();
    }

    Copy copy;
    copy.buffer = buffer->RetainResource();
    copy.bufferRegion.dstOffset = offset;
    copy.bufferRegion.size = size;
    auto stagingOffset = Append(std::move(copy), size);
    if (!stagingOffset) {
        return stagingOffset.ErrorValue();
    }
    std::memcpy(bytes_.data() + stagingOffset.Value(), data, size);
    return {};
}

Result<void> VulkanUploadQueue::EnqueueTexture(const rhi::ITexture& target, const rhi::TextureUploadRegion& region,
    const std::byte* data, std::size_t size) {
    const auto* texture = dynamic_cast<const VulkanTexture*>(&target);
    if (device_ == nullptr || texture == nullptr || !texture->BelongsTo(device_->textures_.get())) {
        return Error{ErrorCode::InvalidHandle, "foreign or closed texture upload target"};
    }
    auto valid = rhi::ValidateTextureUpload(target.Description(), region, data, size);
    if (!valid) {
        return valid.ErrorValue();
    }
    for (const auto& request : pending_) {
        const auto& subresource = request.imageRegion.imageSubresource;
        if (request.texture && request.texture->TrackingState(subresource.mipLevel, subresource.baseArrayLayer) ==
            texture->TrackingState(region.mipLevel, region.arrayLayer)) {
            return Error{ErrorCode::InvalidArgument, "texture subresource is already queued"};
        }
    }

    Copy copy;
    copy.texture = texture->RetainResource();
    copy.finalUsage = region.finalUsage;
    const auto aspect = target.Description().format == rhi::TextureFormat::D32Float ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT;
    copy.imageRegion.imageSubresource = {static_cast<VkImageAspectFlags>(aspect), region.mipLevel, region.arrayLayer, 1};
    copy.imageRegion.imageOffset = {static_cast<std::int32_t>(region.x), static_cast<std::int32_t>(region.y), static_cast<std::int32_t>(region.z)};
    copy.imageRegion.imageExtent = {region.extent.width, region.extent.height, region.extent.depth};

    const auto [rowBytes, rowCount] = valid.Value();
    auto stagingOffset = Append(std::move(copy), rowBytes * rowCount);
    if (!stagingOffset) {
        return stagingOffset.ErrorValue();
    }
    auto* destination = bytes_.data() + stagingOffset.Value();
    for (std::size_t row = 0; row < rowCount; ++row) {
        std::memcpy(destination + row * rowBytes, data + row * region.rowPitch, rowBytes);
    }
    return {};
}

Result<void> VulkanUploadQueue::Record(VulkanCommandList& command, VkBuffer staging, const Copy& copy) {
    using rhi::ResourceState;
    auto& api = device_->commandApi_;
    if (copy.buffer) {
        const auto before = command.StateChanges().Current(*copy.buffer->TrackingState());
        if (auto transition = command.Barrier({{{copy.buffer.get(), before, ResourceState::CopyDst}}, {}, {}}); !transition) {
            return transition.ErrorValue();
        }
        api.CmdCopyBuffer(command.Handle(), staging, copy.buffer->Handle(), copy.bufferRegion);
        return {};
    }

    const auto& subresource = copy.imageRegion.imageSubresource;
    const rhi::TextureBarrierRange range{subresource.mipLevel, 1, subresource.baseArrayLayer, 1};
    if (auto transition = command.Barrier({{}, {{copy.texture.get(), range, ResourceState::Undefined, ResourceState::CopyDst}}, {}});
        !transition) {
        return transition.ErrorValue();
    }
    api.CmdCopyBufferToImage(command.Handle(), staging, copy.texture->Handle(), copy.imageRegion);
    return command.Barrier({{}, {{copy.texture.get(), range, ResourceState::CopyDst, rhi::detail::UploadFinalState(copy.finalUsage)}}, {}});
}

Result<rhi::UploadTicket> VulkanUploadQueue::Submit() {
    if (device_ == nullptr || pending_.empty() || active_ != nullptr) {
        return Error{ErrorCode::InvalidState, "upload queue requires pending requests and an idle batch"}.WithContext("UploadQueue::Submit");
    }
    auto batch = std::make_unique<InFlight>();
    auto staging = device_->CreateBuffer({bytes_.size(), rhi::BufferUsage::CopySrc});
    if (!staging) {
        return staging.ErrorValue();
    }
    batch->staging = std::move(staging).Value();
    if (auto uploaded = batch->staging->Upload(0, bytes_.data(), bytes_.size()); !uploaded) {
        return uploaded.ErrorValue();
    }

    auto command = device_->AllocateCommandList(*pool_);
    if (!command) {
        return command.ErrorValue();
    }
    batch->command = std::move(command).Value();
    if (auto begin = batch->command->Begin(); !begin) {
        return begin.ErrorValue();
    }
    using rhi::ResourceState;
    if (auto transition = batch->command->Barrier({{{batch->staging.get(), ResourceState::Undefined, ResourceState::CopySrc}}, {}, {}});
        !transition) {
        return transition.ErrorValue();
    }
    const auto stagingHandle = static_cast<const VulkanBuffer&>(*batch->staging).Handle();
    for (const auto& copy : pending_) {
        if (auto recorded = Record(*batch->command, stagingHandle, copy); !recorded) {
            return recorded.ErrorValue();
        }
    }
    if (auto end = batch->command->End(); !end) {
        return end.ErrorValue();
    }

    auto fence = device_->CreateFence();
    if (!fence) {
        return fence.ErrorValue();
    }
    batch->fence = std::move(fence).Value();
    auto queue = device_->CreateVulkanGraphicsQueue();
    if (auto submitted = queue->Submit({{batch->command.get()}, {}, {}, batch->fence.get()}); !submitted) {
        return submitted.ErrorValue();
    }

    batch->targets.swap(pending_);
    bytes_.clear();
    active_ = std::move(batch);
    return Ticket(++submitted_);
}

Result<bool> VulkanUploadQueue::Poll(rhi::UploadTicket ticket) {
    if (device_ == nullptr) {
        return Error{ErrorCode::InvalidState, "upload queue device is closed"}.WithContext("UploadQueue::Poll");
    }
    if (!Owns(ticket) || ticket.value > submitted_) {
        return Error{ErrorCode::InvalidHandle, "invalid upload ticket"}.WithContext("UploadQueue::Poll");
    }
    if (ticket.value <= completed_) {
        return true;
    }

    switch (active_->fence->Wait(0)) {
        case rhi::FenceWaitStatus::Success:
            completed_ = submitted_;
            active_.reset();
            return true;
        case rhi::FenceWaitStatus::Timeout:
            return false;
        case rhi::FenceWaitStatus::Error:
            return Error{ErrorCode::BackendFailure, "upload fence poll failed"}.WithContext("UploadQueue::Poll");
    }
    return false;
}

}  // namespace sparrow::vulkan
