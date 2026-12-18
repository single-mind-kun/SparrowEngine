#pragma once

#include <Sparrow/RHI/ResourceBarrier.h>

#include <atomic>
#include <unordered_map>

namespace sparrow::rhi::detail {

struct ResourceStateSlot {
    std::atomic<ResourceState> committed{ResourceState::Undefined};
    std::atomic<bool> alive{true};
};

class ResourceStateChanges {
public:
    Result<void> Add(std::shared_ptr<ResourceStateSlot> slot, ResourceState before, ResourceState after);
    Result<void> Append(const ResourceStateChanges& batch, bool submitting);
    ResourceState Current(const ResourceStateSlot& slot) const;
    void Commit() const;
    void Clear() { changes_.clear(); }

private:
    struct Change {
        std::shared_ptr<ResourceStateSlot> slot;
        ResourceState before;
        ResourceState after;
    };

    std::unordered_map<const ResourceStateSlot*, Change> changes_;
};

Result<void> ValidateBarrier(const BufferBarrier& barrier);
Result<void> ValidateBarrier(const TextureBarrier& barrier);
Result<void> ValidateBarrier(const SwapchainImageBarrier& barrier);
ResourceState UploadFinalState(TextureUsage usage);

}  // namespace sparrow::rhi::detail
