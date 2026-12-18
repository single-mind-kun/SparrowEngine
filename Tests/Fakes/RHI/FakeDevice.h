#pragma once

#include <Sparrow/Foundation/Result.h>

#include <Sparrow/RHI/Device.h>
#include <Sparrow/RHI/Handle.h>

#include "FakeRhiObjects.h"

#include <cstdint>
#include <memory>

namespace sparrow::test {

class FakeBackend;

struct FakeUploadControl {
    bool alive = true;
    bool failSubmit = false;
    bool signal = false;
    int submitCalls = 0;
    int retiredBatches = 0;
    std::shared_ptr<std::mutex> submitMutex = std::make_shared<std::mutex>();
};

// CPU-only Fake 设备：可选关联 FakeBackend 以记录生命周期事件。
class FakeDevice : public sparrow::rhi::IDevice {
public:
    FakeDevice();
    explicit FakeDevice(FakeBackend& backend);
    ~FakeDevice() override;

    template <typename Tag>
    sparrow::Result<void> Validate(const sparrow::rhi::Handle<Tag>& handle) {
        if (!handle.IsValid()) {
            return sparrow::Error{sparrow::ErrorCode::InvalidHandle, "handle is invalid"}.WithContext("FakeDevice::Validate");
        }
        return {};
    }

    sparrow::Result<std::unique_ptr<sparrow::rhi::ICommandList>> CreateCommandList() override {
        return std::unique_ptr<sparrow::rhi::ICommandList>(new FakeCommandList(ownerId_));
    }

    sparrow::Result<std::unique_ptr<sparrow::rhi::IFence>> CreateFence() override {
        return std::unique_ptr<sparrow::rhi::IFence>(new FakeFence(ownerId_));
    }

    sparrow::Result<std::unique_ptr<sparrow::rhi::ISemaphore>> CreateBinarySemaphore() override {
        return std::unique_ptr<sparrow::rhi::ISemaphore>(new FakeSemaphore(ownerId_));
    }

    sparrow::Result<std::unique_ptr<sparrow::rhi::IBuffer>> CreateBuffer(const sparrow::rhi::BufferDesc& desc) override {
        auto validation = sparrow::rhi::ValidateBufferDesc(desc);
        if (!validation) {
            return validation.ErrorValue();
        }
        return std::unique_ptr<sparrow::rhi::IBuffer>(new FakeBuffer(ownerId_, desc));
    }

    Result<std::unique_ptr<rhi::ITexture>> CreateTexture(const rhi::TextureDesc& desc) override;
    Result<std::unique_ptr<rhi::IUploadQueue>> CreateUploadQueue() override;
    Result<std::unique_ptr<rhi::ITextureView>> CreateTextureView(const rhi::ITexture& texture, const rhi::TextureViewDesc& desc) override;
    Result<std::unique_ptr<rhi::IResourceView>> CreateResourceView(const rhi::ITextureView& view, rhi::ResourceViewType type) override;
    Result<std::unique_ptr<rhi::IResourceView>> CreateResourceView(const rhi::IBuffer& buffer, const rhi::BufferViewDesc& desc) override;
    Result<std::unique_ptr<rhi::ISampler>> CreateSampler(const rhi::SamplerDesc& desc) override;
    Result<std::unique_ptr<rhi::IBindingLayout>> CreateBindingLayout(const rhi::BindingLayoutDesc& desc) override;
    Result<std::unique_ptr<rhi::IResourceBindingSet>> CreateResourceBindingSet(const rhi::ResourceBindingSetDesc& desc) override;

    void SetSamplerAnisotropyLimit(float limit) { samplerAnisotropyLimit_ = limit; }

    sparrow::Result<std::unique_ptr<sparrow::rhi::IShaderModule>> CreateShaderModule(const sparrow::rhi::ShaderModuleDesc& desc) override {
        auto validation = sparrow::rhi::ValidateShaderModule(desc);
        if (!validation) {
            return validation.ErrorValue();
        }
        return std::unique_ptr<sparrow::rhi::IShaderModule>(new FakeShaderModule(ownerId_));
    }

    Result<std::unique_ptr<rhi::IGraphicsPipeline>> CreateGraphicsPipeline(const rhi::GraphicsPipelineDesc& desc) override;

    std::unique_ptr<FakeQueue> CreateQueue() {
        return std::make_unique<FakeQueue>(ownerId_, uploads_->submitMutex);
    }

    sparrow::Result<std::unique_ptr<sparrow::rhi::IQueue>> CreateGraphicsQueue() override {
        return std::unique_ptr<sparrow::rhi::IQueue>(CreateQueue().release());
    }

    std::uint64_t OwnerId() const { return ownerId_; }
    FakeUploadControl& UploadControl() { return *uploads_; }
    rhi::ResourceState TextureState(const rhi::ITexture& texture, std::uint32_t mip, std::uint32_t layer) const;

private:
    static std::uint64_t NextOwnerId() {
        static std::uint64_t id = 0;
        return ++id;
    }

    FakeBackend* backend_ = nullptr;
    std::uint64_t ownerId_ = 0;
    std::shared_ptr<FakeUploadControl> uploads_ = std::make_shared<FakeUploadControl>();
    float samplerAnisotropyLimit_ = 1.0f;
};

}  // namespace sparrow::test
