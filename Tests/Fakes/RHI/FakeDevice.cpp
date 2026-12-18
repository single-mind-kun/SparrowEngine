#include "FakeDevice.h"

#include "FakeBackend.h"

#include <limits>
#include <utility>

namespace sparrow::test {
namespace {

class FakeTexture final : public rhi::ITexture {
public:
    FakeTexture(std::uint64_t owner, const rhi::TextureDesc& desc)
        : owner(owner), storage(std::make_shared<const rhi::TextureDesc>(desc)) {}

    const rhi::TextureDesc& Description() const override { return *storage; }

    const std::uint64_t owner;
    const std::shared_ptr<const rhi::TextureDesc> storage;
};

struct FakeTextureViewStorage {
    std::shared_ptr<const rhi::TextureDesc> texture;
    rhi::TextureViewDesc desc;
};

class FakeTextureView final : public FakeRhiObject, public rhi::ITextureView {
public:
    FakeTextureView(std::uint64_t owner, std::shared_ptr<const rhi::TextureDesc> texture, const rhi::TextureViewDesc& desc)
        : FakeRhiObject(owner),
          storage(std::make_shared<const FakeTextureViewStorage>(FakeTextureViewStorage{std::move(texture), desc})) {}

    const rhi::TextureViewDesc& Description() const override { return storage->desc; }
    const rhi::TextureDesc& TextureDescription() const override { return *storage->texture; }

    const std::shared_ptr<const FakeTextureViewStorage> storage;
};

class FakeResourceView final : public FakeRhiObject, public rhi::IResourceView {
public:
    FakeResourceView(std::uint64_t owner, rhi::ResourceViewType type, std::shared_ptr<const void> storage,
        std::optional<rhi::BufferViewDesc> range = std::nullopt, std::uint64_t bufferSize = 0)
        : FakeRhiObject(owner), type_(type), storage_(std::move(storage)), range_(range), bufferSize_(bufferSize) {}

    rhi::ResourceViewType Type() const override { return type_; }
    std::optional<rhi::BufferViewDesc> BufferRange() const override { return range_; }
    std::shared_ptr<const void> RetainStorage() const { return storage_; }
    std::uint64_t BufferSize() const { return bufferSize_; }

private:
    rhi::ResourceViewType type_;
    std::shared_ptr<const void> storage_;
    std::optional<rhi::BufferViewDesc> range_;
    std::uint64_t bufferSize_;
};

class FakeSampler final : public FakeRhiObject, public rhi::ISampler {
public:
    FakeSampler(std::uint64_t owner, const rhi::SamplerDesc& desc)
        : FakeRhiObject(owner), storage(std::make_shared<const rhi::SamplerDesc>(desc)) {}
    const rhi::SamplerDesc& Description() const override { return *storage; }
    const std::shared_ptr<const rhi::SamplerDesc> storage;
};

class FakeBindingLayout final : public FakeRhiObject, public rhi::IBindingLayout {
public:
    FakeBindingLayout(std::uint64_t owner, rhi::BindingLayoutDesc desc)
        : FakeRhiObject(owner), storage(std::make_shared<const rhi::BindingLayoutDesc>(std::move(desc))) {}

    const rhi::BindingLayoutDesc& Description() const override { return *storage; }

    const std::shared_ptr<const rhi::BindingLayoutDesc> storage;
};

}  // namespace

FakeDevice::FakeDevice() : ownerId_(NextOwnerId()) {}

FakeDevice::FakeDevice(FakeBackend& backend) : backend_(&backend), ownerId_(NextOwnerId()) {}

FakeDevice::~FakeDevice() {
    if (backend_ != nullptr) {
        backend_->RecordEvent("DestroyDevice");
        backend_->OnObjectDestroyed();
    }
}

Result<std::unique_ptr<rhi::ITexture>> FakeDevice::CreateTexture(const rhi::TextureDesc& desc) {
    if (auto validation = rhi::ValidateTextureDesc(desc); !validation) {
        return validation.ErrorValue();
    }
    return std::unique_ptr<rhi::ITexture>(std::make_unique<FakeTexture>(ownerId_, desc));
}

Result<std::unique_ptr<rhi::ITextureView>> FakeDevice::CreateTextureView(
    const rhi::ITexture& texture, const rhi::TextureViewDesc& desc) {
    const auto* owned = dynamic_cast<const FakeTexture*>(&texture);
    if (owned == nullptr || owned->owner != ownerId_) {
        return Error{ErrorCode::InvalidHandle, "texture is from another device"}.WithContext("CreateTextureView");
    }
    if (auto validation = rhi::ValidateTextureViewDesc(owned->Description(), desc); !validation) {
        return validation.ErrorValue();
    }
    return std::unique_ptr<rhi::ITextureView>(std::make_unique<FakeTextureView>(ownerId_, owned->storage, desc));
}

Result<std::unique_ptr<rhi::IResourceView>> FakeDevice::CreateResourceView(
    const rhi::ITextureView& view, rhi::ResourceViewType type) {
    const auto* owned = dynamic_cast<const FakeTextureView*>(&view);
    if (owned == nullptr || owned->OwnerId() != ownerId_) {
        return Error{ErrorCode::InvalidHandle, "image view is from another device"}.WithContext("CreateResourceView");
    }
    if (auto result = rhi::ValidateTextureResourceView(view, type); !result) {
        return result.ErrorValue();
    }
    return std::unique_ptr<rhi::IResourceView>(std::make_unique<FakeResourceView>(ownerId_, type, owned->storage));
}

Result<std::unique_ptr<rhi::IResourceView>> FakeDevice::CreateResourceView(
    const rhi::IBuffer& buffer, const rhi::BufferViewDesc& desc) {
    const auto* owned = dynamic_cast<const FakeBuffer*>(&buffer);
    if (owned == nullptr || owned->OwnerId() != ownerId_ || !owned->IsValid()) {
        return Error{ErrorCode::InvalidHandle, "buffer is invalid or from another device"}.WithContext("CreateResourceView");
    }
    constexpr rhi::BufferViewLimits limits{1, std::numeric_limits<std::uint64_t>::max()};
    if (auto result = rhi::ValidateBufferResourceView(buffer, desc, limits); !result) {
        return result.ErrorValue();
    }
    return std::unique_ptr<rhi::IResourceView>(
        std::make_unique<FakeResourceView>(ownerId_, desc.type, owned->RetainStorage(), desc, buffer.Size()));
}

Result<std::unique_ptr<rhi::ISampler>> FakeDevice::CreateSampler(const rhi::SamplerDesc& desc) {
    if (auto validation = rhi::ValidateSamplerDesc(desc, samplerAnisotropyLimit_ > 1.0f, samplerAnisotropyLimit_); !validation) {
        return validation.ErrorValue();
    }
    return std::unique_ptr<rhi::ISampler>(std::make_unique<FakeSampler>(ownerId_, desc));
}

Result<std::unique_ptr<rhi::IBindingLayout>> FakeDevice::CreateBindingLayout(const rhi::BindingLayoutDesc& desc) {
    auto normalized = rhi::NormalizeBindingLayout(desc);
    if (!normalized) {
        return normalized.ErrorValue();
    }
    return std::unique_ptr<rhi::IBindingLayout>(std::make_unique<FakeBindingLayout>(ownerId_, std::move(normalized).Value()));
}

Result<std::unique_ptr<rhi::IResourceBindingSet>> FakeDevice::CreateResourceBindingSet(const rhi::ResourceBindingSetDesc& desc) {
    const auto* layout = dynamic_cast<const FakeBindingLayout*>(desc.layout);
    if (layout == nullptr || layout->OwnerId() != ownerId_) {
        return Error{ErrorCode::InvalidHandle, "foreign binding layout"}.WithContext("CreateResourceBindingSet");
    }
    auto writes = rhi::NormalizeResourceWrites(desc);
    if (!writes) {
        return writes.ErrorValue();
    }
    auto storage = std::make_shared<FakeBindingSetStorage>();
    storage->layout = layout->storage;
    for (const auto& write : writes.Value()) {
        if (write.sampler != nullptr) {
            const auto* sampler = dynamic_cast<const FakeSampler*>(write.sampler);
            if (sampler == nullptr || sampler->OwnerId() != ownerId_) {
                return Error{ErrorCode::InvalidHandle, "foreign sampler"}.WithContext("CreateResourceBindingSet");
            }
            storage->resources.push_back(sampler->storage);
            continue;
        }
        const auto* resource = dynamic_cast<const FakeResourceView*>(write.resource);
        if (resource == nullptr || resource->OwnerId() != ownerId_) {
            return Error{ErrorCode::InvalidHandle, "foreign resource view"}.WithContext("CreateResourceBindingSet");
        }
        storage->resources.push_back(resource->RetainStorage());
        if (rhi::FindBindingSlot(*storage->layout, write.binding)->dynamicOffset) {
            storage->dynamicBindings.push_back({*resource->BufferRange(), resource->BufferSize(), 1});
        }
    }
    return std::unique_ptr<rhi::IResourceBindingSet>(std::make_unique<FakeResourceBindingSet>(ownerId_, std::move(storage)));
}

Result<std::unique_ptr<rhi::IGraphicsPipeline>> FakeDevice::CreateGraphicsPipeline(const rhi::GraphicsPipelineDesc& desc) {
    if (auto result = rhi::ValidateGraphicsPipeline(desc); !result) {
        return result.ErrorValue();
    }
    if (auto result = rhi::ValidatePushConstantRanges(desc.pushConstants, 128); !result) {
        return result.ErrorValue();
    }
    if (desc.setLayouts.size() > 4) {
        return Error{ErrorCode::InvalidPipelineDescription, "descriptor set count exceeds the device limit"}
            .WithContext("CreateGraphicsPipeline");
    }
    std::vector<std::shared_ptr<const rhi::BindingLayoutDesc>> layouts;
    layouts.reserve(desc.setLayouts.size());
    for (const auto* layout : desc.setLayouts) {
        const auto* owned = dynamic_cast<const FakeBindingLayout*>(layout);
        if (owned == nullptr || owned->OwnerId() != ownerId_) {
            return Error{ErrorCode::InvalidHandle, "binding layout is from another device"}.WithContext("CreateGraphicsPipeline");
        }
        layouts.push_back(owned->storage);
    }
    return std::unique_ptr<rhi::IGraphicsPipeline>(
        std::make_unique<FakeGraphicsPipeline>(ownerId_, rhi::PipelineAttachmentFormats(desc), std::move(layouts)));
}

}  // namespace sparrow::test
