#include "ResourceStateTracking.h"

namespace sparrow::rhi::detail {
namespace {

bool Supports(BufferUsage usage, ResourceState state) {
    switch (state) {
        case ResourceState::Undefined: return true;
        case ResourceState::CopySrc: return (usage & BufferUsage::CopySrc) != BufferUsage::None;
        case ResourceState::CopyDst: return (usage & BufferUsage::CopyDst) != BufferUsage::None;
        case ResourceState::VertexRead: return (usage & BufferUsage::Vertex) != BufferUsage::None;
        case ResourceState::ConstantRead: return (usage & BufferUsage::Constant) != BufferUsage::None;
        case ResourceState::ShaderRead:
        case ResourceState::StorageReadWrite: return (usage & BufferUsage::Storage) != BufferUsage::None;
        default: return false;
    }
}

bool Supports(TextureUsage usage, ResourceState state) {
    switch (state) {
        case ResourceState::Undefined: return true;
        case ResourceState::CopySrc: return (usage & TextureUsage::CopySrc) != TextureUsage::None;
        case ResourceState::CopyDst: return (usage & TextureUsage::CopyDst) != TextureUsage::None;
        case ResourceState::ShaderRead: return (usage & TextureUsage::Sampled) != TextureUsage::None;
        case ResourceState::StorageReadWrite: return (usage & TextureUsage::Storage) != TextureUsage::None;
        case ResourceState::ColorAttachment: return (usage & TextureUsage::ColorAttachment) != TextureUsage::None;
        case ResourceState::DepthAttachment: return (usage & TextureUsage::DepthAttachment) != TextureUsage::None;
        default: return false;
    }
}

}  // namespace

ResourceState UploadFinalState(TextureUsage usage) {
    switch (usage) {
        case TextureUsage::Sampled: return ResourceState::ShaderRead;
        case TextureUsage::Storage: return ResourceState::StorageReadWrite;
        case TextureUsage::CopySrc: return ResourceState::CopySrc;
        case TextureUsage::ColorAttachment: return ResourceState::ColorAttachment;
        case TextureUsage::DepthAttachment: return ResourceState::DepthAttachment;
        default: return ResourceState::Undefined;
    }
}

Result<void> ValidateBarrier(const BufferBarrier& barrier) {
    if (barrier.buffer == nullptr) {
        return Error{ErrorCode::InvalidHandle, "null buffer in resource barrier"};
    }
    const auto usage = barrier.buffer->Usage();
    if (barrier.after == ResourceState::Undefined || !Supports(usage, barrier.before) || !Supports(usage, barrier.after)) {
        return Error{ErrorCode::InvalidArgument, "buffer usage does not support resource state"};
    }
    return {};
}

Result<void> ValidateBarrier(const TextureBarrier& barrier) {
    if (barrier.texture == nullptr) {
        return Error{ErrorCode::InvalidHandle, "null texture in resource barrier"};
    }
    const auto& desc = barrier.texture->Description();
    const auto& range = barrier.range;
    if (range.mipCount == 0 || range.layerCount == 0 || range.firstMip >= desc.mipLevels ||
        range.mipCount > desc.mipLevels - range.firstMip || range.firstLayer >= desc.arrayLayers ||
        range.layerCount > desc.arrayLayers - range.firstLayer) {
        return Error{ErrorCode::OutOfRange, "texture resource barrier exceeds subresource bounds"};
    }
    if (barrier.after == ResourceState::Undefined || !Supports(desc.usage, barrier.before) || !Supports(desc.usage, barrier.after)) {
        return Error{ErrorCode::InvalidArgument, "texture usage does not support resource state"};
    }
    return {};
}

Result<void> ValidateBarrier(const SwapchainImageBarrier& barrier) {
    if (!barrier.image) {
        return Error{ErrorCode::InvalidHandle, "null swapchain image in resource barrier"};
    }
    const auto allowed = [](ResourceState state) { return state == ResourceState::Present || state == ResourceState::ColorAttachment; };
    if (!allowed(barrier.after) || (barrier.before != ResourceState::Undefined && !allowed(barrier.before))) {
        return Error{ErrorCode::InvalidArgument, "unsupported swapchain image state"};
    }
    return {};
}

Result<void> ResourceStateChanges::Add(std::shared_ptr<ResourceStateSlot> slot, ResourceState before, ResourceState after) {
    const auto* identity = slot.get();
    if (identity == nullptr || !slot->alive.load()) {
        return Error{ErrorCode::InvalidHandle, "resource state belongs to a retired object"};
    }
    if (!changes_.emplace(identity, Change{std::move(slot), before, after}).second) {
        return Error{ErrorCode::InvalidArgument, "overlapping resource states in one barrier batch"};
    }
    return {};
}

Result<void> ResourceStateChanges::Append(const ResourceStateChanges& batch, bool submitting) {
    for (const auto& [identity, change] : batch.changes_) {
        if (!change.slot->alive.load()) {
            return Error{ErrorCode::InvalidHandle, "resource in barrier has been retired"};
        }
        const auto found = changes_.find(identity);
        if (found != changes_.end()) {
            if (found->second.after != change.before) {
                return Error{ErrorCode::InvalidState, "resource barrier before state disagrees with prior commands"};
            }
        } else if (submitting && change.slot->committed.load() != change.before) {
            return Error{ErrorCode::InvalidState, "resource barrier before state is stale"};
        }
    }
    for (const auto& [identity, change] : batch.changes_) {
        auto inserted = changes_.try_emplace(identity, change);
        inserted.first->second.after = change.after;
    }
    return {};
}

ResourceState ResourceStateChanges::Current(const ResourceStateSlot& slot) const {
    const auto found = changes_.find(&slot);
    return found == changes_.end() ? slot.committed.load() : found->second.after;
}

void ResourceStateChanges::Commit() const {
    for (const auto& [identity, change] : changes_) {
        change.slot->committed.store(change.after);
    }
}

}  // namespace sparrow::rhi::detail
