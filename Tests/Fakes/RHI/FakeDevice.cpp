#include "FakeDevice.h"

#include "FakeBackend.h"

#include <limits>
#include <list>
#include <utility>
#include <variant>

namespace sparrow::test {
namespace {

struct FakeTextureUpload {
    rhi::TextureUploadRegion region;
    std::vector<std::byte> bytes;
};

class FakeTexture final : public rhi::ITexture, public FakeTextureState {
public:
    FakeTexture(std::uint64_t owner, const rhi::TextureDesc& desc)
        : FakeTextureState(owner, desc), storage(std::make_shared<const rhi::TextureDesc>(desc)),
          uploads(std::make_shared<std::list<FakeTextureUpload>>()) {}

    const rhi::TextureDesc& Description() const override { return *storage; }

    const std::shared_ptr<const rhi::TextureDesc> storage;
    const std::shared_ptr<std::list<FakeTextureUpload>> uploads;
};

class FakeUploadQueue final : public rhi::IUploadQueue {
public:
    FakeUploadQueue(std::uint64_t owner, std::shared_ptr<FakeUploadControl> control)
        : owner_(owner), control_(std::move(control)) {}

    ~FakeUploadQueue() override { Complete(); }

    Result<void> EnqueueBuffer(const rhi::IBuffer& target, std::uint64_t offset,
        const std::byte* data, std::size_t size) override {
        const auto* buffer = dynamic_cast<const FakeBuffer*>(&target);
        if (!control_->alive || buffer == nullptr || !buffer->IsValid() || buffer->OwnerId() != owner_) {
            return Error{ErrorCode::InvalidHandle, "foreign or closed buffer upload target"};
        }
        if (auto valid = rhi::ValidateBufferUpload(target, offset, data, size); !valid) {
            return valid.ErrorValue();
        }
        pending_.emplace_back(BufferCopy{buffer->RetainUploadTarget(), buffer->RetainState(),
            static_cast<std::size_t>(offset), {data, data + size}});
        return {};
    }

    Result<void> EnqueueTexture(const rhi::ITexture& target, const rhi::TextureUploadRegion& region,
        const std::byte* data, std::size_t size) override {
        const auto* texture = dynamic_cast<const FakeTexture*>(&target);
        if (!control_->alive || texture == nullptr || texture->OwnerId() != owner_) {
            return Error{ErrorCode::InvalidHandle, "foreign or closed texture upload target"};
        }
        auto valid = rhi::ValidateTextureUpload(target.Description(), region, data, size);
        if (!valid) {
            return valid.ErrorValue();
        }
        for (const auto& request : pending_) {
            const auto* copy = std::get_if<TextureCopy>(&request);
            if (copy != nullptr && copy->target == texture->uploads && copy->upload.front().region.mipLevel == region.mipLevel &&
                copy->upload.front().region.arrayLayer == region.arrayLayer) {
                return Error{ErrorCode::InvalidArgument, "texture subresource is already queued"};
            }
        }
        const auto [rowBytes, rowCount] = valid.Value();
        FakeTextureUpload upload{region, std::vector<std::byte>(rowBytes * rowCount)};
        for (std::size_t row = 0; row < rowCount; ++row) {
            std::memcpy(upload.bytes.data() + row * rowBytes, data + row * region.rowPitch, rowBytes);
        }
        upload.region.rowPitch = rowBytes;
        TextureCopy copy{texture->uploads, texture->TrackingState(region.mipLevel, region.arrayLayer), {}};
        copy.upload.push_back(std::move(upload));
        pending_.emplace_back(std::move(copy));
        return {};
    }

    Result<rhi::UploadTicket> Submit() override {
        if (!control_->alive || pending_.empty() || !active_.empty()) {
            return Error{ErrorCode::InvalidState, "upload queue requires pending requests and an idle batch"};
        }
        const std::lock_guard<std::mutex> lock(*control_->submitMutex);
        rhi::detail::ResourceStateChanges states;
        using rhi::ResourceState;
        for (const auto& request : pending_) {
            rhi::detail::ResourceStateChanges change;
            Result<void> added;
            if (const auto* buffer = std::get_if<BufferCopy>(&request)) {
                added = change.Add(buffer->state, states.Current(*buffer->state), ResourceState::CopyDst);
            } else {
                const auto& texture = std::get<TextureCopy>(request);
                added = change.Add(texture.state, ResourceState::Undefined,
                    rhi::detail::UploadFinalState(texture.upload.front().region.finalUsage));
            }
            if (!added) {
                return added.ErrorValue();
            }
            if (auto merged = states.Append(change, true); !merged) {
                return merged.ErrorValue();
            }
        }
        ++control_->submitCalls;
        if (control_->failSubmit) {
            return Error{ErrorCode::BackendFailure, "injected upload submission failure"};
        }
        states.Commit();
        active_.swap(pending_);
        return Ticket(++submitted_);
    }

    Result<bool> Poll(rhi::UploadTicket ticket) override {
        if (!control_->alive) {
            return Error{ErrorCode::InvalidState, "upload queue device is closed"};
        }
        if (!Owns(ticket) || ticket.value > submitted_) {
            return Error{ErrorCode::InvalidHandle, "invalid upload ticket"};
        }
        if (ticket.value > completed_ && control_->signal) {
            Complete();
            control_->signal = false;
        }
        return ticket.value <= completed_;
    }

private:
    struct BufferCopy {
        std::shared_ptr<std::vector<std::byte>> target;
        std::shared_ptr<rhi::detail::ResourceStateSlot> state;
        std::size_t offset;
        std::vector<std::byte> bytes;
    };

    struct TextureCopy {
        std::shared_ptr<std::list<FakeTextureUpload>> target;
        std::shared_ptr<rhi::detail::ResourceStateSlot> state;
        std::list<FakeTextureUpload> upload;
    };

    void Complete() {
        if (active_.empty()) {
            return;
        }
        for (auto& request : active_) {
            if (const auto* copy = std::get_if<BufferCopy>(&request)) {
                std::memcpy(copy->target->data() + copy->offset, copy->bytes.data(), copy->bytes.size());
            } else {
                auto& texture = std::get<TextureCopy>(request);
                texture.target->splice(texture.target->end(), texture.upload);
            }
        }
        completed_ = submitted_;
        ++control_->retiredBatches;
        active_.clear();
    }

    std::uint64_t owner_;
    std::shared_ptr<FakeUploadControl> control_;
    std::vector<std::variant<BufferCopy, TextureCopy>> pending_;
    std::vector<std::variant<BufferCopy, TextureCopy>> active_;
    std::uint64_t submitted_ = 0;
    std::uint64_t completed_ = 0;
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
    uploads_->alive = false;
    if (backend_ != nullptr) {
        backend_->RecordEvent("DestroyDevice");
        backend_->OnObjectDestroyed();
    }
}

Result<std::unique_ptr<rhi::IUploadQueue>> FakeDevice::CreateUploadQueue() {
    return std::unique_ptr<rhi::IUploadQueue>(std::make_unique<FakeUploadQueue>(ownerId_, uploads_));
}

rhi::ResourceState FakeDevice::TextureState(const rhi::ITexture& texture, std::uint32_t mip, std::uint32_t layer) const {
    return dynamic_cast<const FakeTextureState&>(texture).TrackingState(mip, layer)->committed.load();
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
    if (owned == nullptr || owned->OwnerId() != ownerId_) {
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
