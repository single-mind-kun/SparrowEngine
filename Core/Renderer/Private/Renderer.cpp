#include <Sparrow/Renderer/Renderer.h>

#include "Passes/TrianglePass.h"

#include <utility>

namespace sparrow::renderer {

Renderer::Renderer(sparrow::rhi::ISwapchain* swapchain, sparrow::rhi::IDevice* device, sparrow::rhi::IQueue* queue)
    : swapchain_(swapchain), device_(device), queue_(queue) {
    for (auto& context : contexts_) {
        context.commandList = device_->CreateCommandList().Value();
        context.fence = device_->CreateFence().Value();
        context.imageAvailable = device_->CreateBinarySemaphore().Value();
        context.renderFinished = device_->CreateBinarySemaphore().Value();
    }
}

Renderer::~Renderer() = default;

sparrow::Result<void> Renderer::InitializeMvpTriangle(IAssetReader& assetReader) {
    auto pass = TrianglePass::Create(*device_, assetReader, sparrow::rhi::ColorFormat::Bgra8Srgb);
    if (!pass) {
        return pass.ErrorValue();
    }
    trianglePass_ = std::move(pass).Value();
    return {};
}

void Renderer::SetSwapchainFactory(SwapchainFactory factory) {
    swapchainFactory_ = std::move(factory);
}

void Renderer::OnFramebufferExtent(sparrow::rhi::Extent2D extent) {
    pendingExtent_ = extent;
    if (extent.width == 0 || extent.height == 0) {
        state_ = RendererState::PausedZeroExtent;
    } else {
        state_ = RendererState::RecreatePending;
    }
}

sparrow::Result<void> Renderer::Recreate() {
    if (!swapchainFactory_) {
        return sparrow::Error{sparrow::ErrorCode::InvalidState, "no swapchain factory"}.WithContext("Renderer::Recreate");
    }
    for (auto& context : contexts_) {
        context.fence->Wait(UINT64_MAX);
    }
    auto waitIdle = queue_->WaitIdle();
    if (!waitIdle) {
        return waitIdle.ErrorValue();
    }
    auto desc = swapchain_->Description();
    const auto oldFormat = desc.format;
    desc.extent = pendingExtent_;
    auto newSwapchain = swapchainFactory_(desc);
    if (!newSwapchain) {
        return newSwapchain.ErrorValue();
    }
    swapchain_ = newSwapchain.Value();
    const auto newFormat = swapchain_->Description().format;
    if (newFormat != oldFormat) {
        auto rebuild = trianglePass_->RecreatePipeline(newFormat);
        if (!rebuild) {
            return rebuild.ErrorValue();
        }
    }
    state_ = RendererState::Active;
    recreateCount_++;
    return {};
}

sparrow::Result<FrameStatus> Renderer::RenderFrame() {
    if (!trianglePass_) {
        return sparrow::Error{sparrow::ErrorCode::InvalidState, "triangle pass not initialized"}.WithContext("Renderer::RenderFrame");
    }
    if (state_ == RendererState::PausedZeroExtent) {
        return FrameStatus::Paused;
    }
    if (state_ == RendererState::RecreatePending) {
        auto recreate = Recreate();
        if (!recreate) {
            state_ = RendererState::Failed;
            return recreate.ErrorValue();
        }
    }
    auto begin = BeginFrame();
    if (!begin) {
        return begin.ErrorValue();
    }
    if (begin.Value().status == FrameStatus::NeedsRecreate) {
        state_ = RendererState::RecreatePending;
        return FrameStatus::NeedsRecreate;
    }
    if (begin.Value().status != FrameStatus::Ready) {
        return begin.Value().status;
    }
    auto token = std::move(begin.Value().token).value();
    const std::uint32_t imageIndex = token.ImageIndex();
    return EndFrame(std::move(token), [this, imageIndex](sparrow::rhi::ICommandList& commandList, std::uint32_t) -> sparrow::Result<void> {
        using sparrow::rhi::ResourceState;
        auto image = swapchain_->ImageResource(imageIndex);
        if (!image) {
            return sparrow::Error{sparrow::ErrorCode::InvalidHandle, "acquired swapchain image is unavailable"};
        }
        auto toRender = commandList.Barrier({{}, {}, {{image, image->CurrentState(), ResourceState::ColorAttachment}}});
        if (!toRender) {
            return sparrow::Result<void>(toRender.ErrorValue());
        }
        sparrow::rhi::RenderingTarget target;
        target.extent = swapchain_->Extent();
        target.colorView = swapchain_->ColorView(imageIndex);
        auto record = trianglePass_->Record(commandList, target);
        if (!record) {
            return sparrow::Result<void>(record.ErrorValue());
        }
        return commandList.Barrier({{}, {}, {{std::move(image), ResourceState::ColorAttachment, ResourceState::Present}}});
    });
}

sparrow::Result<BeginFrameResult> Renderer::BeginFrame() {
    if (failed_) {
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "renderer is in failed state"}.WithContext("Renderer::BeginFrame");
    }
    if (frameOpen_) {
        return sparrow::Error{sparrow::ErrorCode::InvalidFrameState, "a frame is already open"}.WithContext("Renderer::BeginFrame");
    }

    auto& context = contexts_[currentIndex_];

    if (contextUsed_[currentIndex_]) {
        const auto wait = context.fence->Wait(UINT64_MAX);
        if (wait == sparrow::rhi::FenceWaitStatus::Timeout || wait == sparrow::rhi::FenceWaitStatus::Error) {
            return sparrow::Error{sparrow::ErrorCode::BackendFailure, "fence wait failed"}.WithContext("Renderer::BeginFrame");
        }
        auto resetFence = context.fence->Reset();
        if (!resetFence) {
            return resetFence.ErrorValue();
        }
    }
    contextUsed_[currentIndex_] = true;

    const auto acquired = swapchain_->Acquire(context.imageAvailable.get());
    if (acquired.status == sparrow::rhi::AcquireStatus::OutOfDate) {
        return BeginFrameResult{FrameStatus::NeedsRecreate, std::nullopt};
    }
    if (acquired.status == sparrow::rhi::AcquireStatus::Error || !acquired.imageIndex) {
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "swapchain acquire failed"}.WithContext("Renderer::BeginFrame");
    }

    auto resetCommand = context.commandList->Reset();
    if (!resetCommand) {
        return resetCommand.ErrorValue();
    }
    auto beginCommand = context.commandList->Begin();
    if (!beginCommand) {
        return beginCommand.ErrorValue();
    }

    frameOpen_ = true;

    FrameToken token;
    token.valid_ = true;
    token.rendererId_ = this;
    token.contextIndex_ = currentIndex_;
    token.imageIndex_ = *acquired.imageIndex;
    token.generation_ = generation_;
    token.commandList_ = context.commandList.get();

    return BeginFrameResult{FrameStatus::Ready, std::move(token)};
}

sparrow::Result<FrameStatus> Renderer::EndFrame(FrameToken&& token, EncodeFn encode) {
    if (failed_) {
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "renderer is in failed state"}.WithContext("Renderer::EndFrame");
    }
    if (!token.valid_ || token.rendererId_ != this) {
        return sparrow::Error{sparrow::ErrorCode::InvalidFrameState, "invalid or foreign frame token"}.WithContext("Renderer::EndFrame");
    }
    if (!frameOpen_ || token.contextIndex_ != currentIndex_ || token.generation_ != generation_) {
        return sparrow::Error{sparrow::ErrorCode::InvalidFrameState, "stale frame token"}.WithContext("Renderer::EndFrame");
    }

    auto& context = contexts_[currentIndex_];

    if (encode) {
        auto encodeResult = encode(*context.commandList, token.imageIndex_);
        if (!encodeResult) {
            frameOpen_ = false;
            return encodeResult.ErrorValue();
        }
    }

    auto endCommand = context.commandList->End();
    if (!endCommand) {
        frameOpen_ = false;
        return endCommand.ErrorValue();
    }

    sparrow::rhi::QueueSubmitDesc submitDesc;
    submitDesc.commandLists = {context.commandList.get()};
    submitDesc.waitSemaphores = {context.imageAvailable.get()};
    submitDesc.signalSemaphores = {context.renderFinished.get()};
    submitDesc.completionFence = context.fence.get();

    auto submitResult = queue_->Submit(submitDesc);
    if (!submitResult) {
        failed_ = true;
        frameOpen_ = false;
        return submitResult.ErrorValue();
    }

    const auto presentStatus = queue_->Present(swapchain_, token.imageIndex_, context.renderFinished.get());

    auto waitIdle = queue_->WaitIdle();
    if (!waitIdle) {
        frameOpen_ = false;
        return waitIdle.ErrorValue();
    }

    frameOpen_ = false;
    token.Invalidate();
    generation_++;
    frameCount_++;
    currentIndex_ = (currentIndex_ + 1) % 2;

    if (presentStatus == sparrow::rhi::PresentStatus::Suboptimal || presentStatus == sparrow::rhi::PresentStatus::OutOfDate) {
        return FrameStatus::NeedsRecreate;
    }
    if (presentStatus == sparrow::rhi::PresentStatus::Error) {
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "present failed"}.WithContext("Renderer::EndFrame");
    }
    return FrameStatus::Rendered;
}

}  // namespace sparrow::renderer
