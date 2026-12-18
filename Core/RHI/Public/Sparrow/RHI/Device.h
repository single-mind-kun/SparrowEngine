#pragma once

#include <Sparrow/Foundation/Result.h>

#include <Sparrow/RHI/Buffer.h>
#include <Sparrow/RHI/BindingLayout.h>
#include <Sparrow/RHI/GraphicsPipeline.h>
#include <Sparrow/RHI/Queue.h>
#include <Sparrow/RHI/ResourceBinding.h>
#include <Sparrow/RHI/ResourceView.h>
#include <Sparrow/RHI/Sampler.h>
#include <Sparrow/RHI/ShaderModule.h>
#include <Sparrow/RHI/Texture.h>
#include <Sparrow/RHI/UploadQueue.h>

#include <memory>

namespace sparrow::rhi {

class ICommandList;
class IFence;
class ISemaphore;

// 逻辑设备接口：不可复制，公共头不包含任何具体 SDK 类型。
class IDevice {
public:
    IDevice(const IDevice&) = delete;
    IDevice& operator=(const IDevice&) = delete;

    virtual ~IDevice() = default;

    virtual sparrow::Result<std::unique_ptr<ICommandList>> CreateCommandList() = 0;
    virtual sparrow::Result<std::unique_ptr<IFence>> CreateFence() = 0;
    virtual sparrow::Result<std::unique_ptr<ISemaphore>> CreateBinarySemaphore() = 0;
    virtual sparrow::Result<std::unique_ptr<IBuffer>> CreateBuffer(const BufferDesc& desc) = 0;
    virtual Result<std::unique_ptr<ITexture>> CreateTexture(const TextureDesc& desc) = 0;
    virtual Result<std::unique_ptr<ITextureView>> CreateTextureView(const ITexture& texture, const TextureViewDesc& desc) = 0;
    virtual Result<std::unique_ptr<IResourceView>> CreateResourceView(const ITextureView& view, ResourceViewType type) = 0;
    virtual Result<std::unique_ptr<IResourceView>> CreateResourceView(const IBuffer& buffer, const BufferViewDesc& desc) = 0;
    virtual Result<std::unique_ptr<ISampler>> CreateSampler(const SamplerDesc& desc) = 0;
    virtual Result<std::unique_ptr<IBindingLayout>> CreateBindingLayout(const BindingLayoutDesc& desc) = 0;
    virtual Result<std::unique_ptr<IResourceBindingSet>> CreateResourceBindingSet(const ResourceBindingSetDesc& desc) = 0;
    virtual sparrow::Result<std::unique_ptr<IShaderModule>> CreateShaderModule(const ShaderModuleDesc& desc) = 0;
    virtual sparrow::Result<std::unique_ptr<IGraphicsPipeline>> CreateGraphicsPipeline(const GraphicsPipelineDesc& desc) = 0;
    virtual sparrow::Result<std::unique_ptr<IQueue>> CreateGraphicsQueue() = 0;
    virtual Result<std::unique_ptr<IQueue>> CreatePresentQueue() { return CreateGraphicsQueue(); }
    virtual Result<std::unique_ptr<IUploadQueue>> CreateUploadQueue() = 0;

protected:
    IDevice() = default;
};

}  // namespace sparrow::rhi
