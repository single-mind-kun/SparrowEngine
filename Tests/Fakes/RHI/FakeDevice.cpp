#include "FakeDevice.h"

#include "FakeBackend.h"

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

class FakeTextureView final : public FakeRhiObject, public rhi::ITextureView {
public:
    FakeTextureView(std::uint64_t owner, std::shared_ptr<const rhi::TextureDesc> texture, const rhi::TextureViewDesc& desc)
        : FakeRhiObject(owner), texture_(std::move(texture)), desc_(desc) {}

    const rhi::TextureViewDesc& Description() const override { return desc_; }
    const rhi::TextureDesc& TextureDescription() const override { return *texture_; }

private:
    std::shared_ptr<const rhi::TextureDesc> texture_;
    rhi::TextureViewDesc desc_;
};

class FakeSampler final : public rhi::ISampler {
public:
    explicit FakeSampler(const rhi::SamplerDesc& desc) : desc_(desc) {}
    const rhi::SamplerDesc& Description() const override { return desc_; }

private:
    rhi::SamplerDesc desc_;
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

Result<std::unique_ptr<rhi::ISampler>> FakeDevice::CreateSampler(const rhi::SamplerDesc& desc) {
    if (auto validation = rhi::ValidateSamplerDesc(desc, samplerAnisotropyLimit_ > 1.0f, samplerAnisotropyLimit_); !validation) {
        return validation.ErrorValue();
    }
    return std::unique_ptr<rhi::ISampler>(std::make_unique<FakeSampler>(desc));
}

}  // namespace sparrow::test
