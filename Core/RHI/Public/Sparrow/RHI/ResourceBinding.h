#pragma once

#include <Sparrow/RHI/BindingLayout.h>
#include <Sparrow/RHI/ResourceView.h>
#include <Sparrow/RHI/Sampler.h>

#include <cstdint>
#include <vector>

namespace sparrow::rhi {

struct ResourceBindingWrite {
    std::uint32_t binding = 0;
    std::uint32_t arrayIndex = 0;
    const IResourceView* resource = nullptr;
    const ISampler* sampler = nullptr;
};

struct ResourceBindingSetDesc {
    const IBindingLayout* layout = nullptr;
    std::vector<ResourceBindingWrite> writes;
};

struct DynamicBufferBinding {
    BufferViewDesc view;
    std::uint64_t bufferSize;
    std::uint64_t alignment;
};

class IResourceBindingSet {
public:
    IResourceBindingSet(const IResourceBindingSet&) = delete;
    IResourceBindingSet& operator=(const IResourceBindingSet&) = delete;
    virtual ~IResourceBindingSet() = default;

    virtual const BindingLayoutDesc& Layout() const = 0;

protected:
    IResourceBindingSet() = default;
};

const BindingSlotDesc* FindBindingSlot(const BindingLayoutDesc& layout, std::uint32_t binding);
Result<std::vector<ResourceBindingWrite>> NormalizeResourceWrites(const ResourceBindingSetDesc& desc);
Result<void> ValidateDynamicOffsets(const std::vector<DynamicBufferBinding>& bindings, const std::vector<std::uint32_t>& offsets);

}  // namespace sparrow::rhi
