#include <Sparrow/Renderer/Renderer.h>

#include "Passes/TrianglePass.h"

#include <utility>

namespace sparrow::renderer {

Renderer::Renderer(sparrow::rhi::ISwapchain* swapchain, sparrow::rhi::IDevice* device, sparrow::rhi::IQueue* queue)
    : Renderer(swapchain, device, queue, queue) {
    if (auto initialized = Initialize({}); !initialized) {
        initializationError_ = initialized.ErrorValue();
        state_ = RendererState::Failed;
    }
}

Renderer::Renderer(rhi::ISwapchain* swapchain, rhi::IDevice* device, rhi::IQueue* graphicsQueue, rhi::IQueue* presentQueue)
    : swapchain_(swapchain), device_(device), queue_(graphicsQueue), presentQueue_(presentQueue ? presentQueue : graphicsQueue) {}

Renderer::~Renderer() { (void)Drain(); }

Result<std::unique_ptr<Renderer>> Renderer::Create(rhi::ISwapchain* swapchain, rhi::IDevice* device, rhi::IQueue* graphicsQueue,
    const RendererConfig& config, rhi::IQueue* presentQueue) {
    auto renderer = std::unique_ptr<Renderer>(new Renderer(swapchain, device, graphicsQueue, presentQueue));
    if (auto initialized = renderer->Initialize(config); !initialized) {
        return initialized.ErrorValue();
    }
    return renderer;
}

Result<void> Renderer::Initialize(const RendererConfig& config) {
    if (swapchain_ == nullptr || device_ == nullptr || queue_ == nullptr || config.frameSlots < 1 || config.frameSlots > 3) {
        return Error{ErrorCode::InvalidArgument, "renderer requires a swapchain, device, graphics queue and one to three frame slots"}
            .WithContext("Renderer::Create");
    }
    std::vector<FrameContext> contexts(config.frameSlots);
    for (auto& context : contexts) {
        auto command = device_->CreateCommandList();
        if (!command) { return command.ErrorValue(); }
        auto fence = device_->CreateFence();
        if (!fence) { return fence.ErrorValue(); }
        auto semaphore = device_->CreateBinarySemaphore();
        if (!semaphore) { return semaphore.ErrorValue(); }
        context.commandList = std::move(command).Value();
        context.fence = std::move(fence).Value();
        context.imageAvailable = std::move(semaphore).Value();
    }
    if (auto refreshed = RefreshPresentSemaphores(); !refreshed) {
        return refreshed.ErrorValue();
    }
    contexts_.swap(contexts);
    pendingExtent_ = swapchain_->Extent();
    return {};
}

Result<void> Renderer::RefreshPresentSemaphores() {
    const auto imageCount = swapchain_->ImageCount();
    if (imageCount == 0) {
        return Error{ErrorCode::InvalidArgument, "renderer requires a swapchain with images"}.WithContext("Renderer::Create");
    }
    std::vector<std::unique_ptr<rhi::ISemaphore>> semaphores;
    semaphores.reserve(imageCount);
    for (std::uint32_t i = 0; i < imageCount; ++i) {
        auto semaphore = device_->CreateBinarySemaphore();
        if (!semaphore) { return semaphore.ErrorValue(); }
        semaphores.push_back(std::move(semaphore).Value());
    }
    renderFinished_.swap(semaphores);
    return {};
}

Result<void> Renderer::Retire(FrameContext& context) {
    if (context.inFlight) {
        if (context.fence->Wait(UINT64_MAX) != rhi::FenceWaitStatus::Success) {
            return Error{ErrorCode::BackendFailure, "frame fence wait failed"}.WithContext("Renderer::Retire");
        }
        context.inFlight = false;
        context.fenceNeedsReset = true;
        context.retained.clear();
    }
    return {};
}

Result<void> Renderer::Drain() {
    if (contexts_.empty()) {
        return {};
    }
    std::optional<Error> failure;
    for (auto& context : contexts_) {
        if (context.acquirePending) {
            // Abandoned frames still need to consume the WSI acquire signal.
            auto consumed = queue_->Submit({{}, {context.imageAvailable.get()}, {}, nullptr});
            if (consumed) {
                context.acquirePending = false;
            } else if (!failure) {
                failure = consumed.ErrorValue();
            }
        }
    }

    const auto graphicsIdle = queue_->WaitIdle();
    const auto presentIdle = presentQueue_ != queue_ ? presentQueue_->WaitIdle() : graphicsIdle;
    if (!graphicsIdle) { return graphicsIdle.ErrorValue(); }
    if (!presentIdle) { return presentIdle.ErrorValue(); }
    if (failure) { return *failure; }
    for (auto& context : contexts_) {
        if (auto retired = Retire(context); !retired) { return retired.ErrorValue(); }
    }
    return {};
}

bool Renderer::Owns(const FrameToken& token) const {
    return frameOpen_ && token.valid_ && token.rendererId_ == this && token.contextIndex_ == currentIndex_ &&
        token.generation_ == generation_;
}

Result<void> Renderer::RetainForFrame(const FrameToken& token, std::shared_ptr<const void> resource) {
    if (!Owns(token)) {
        return Error{ErrorCode::InvalidFrameState, "invalid or stale frame token"}.WithContext("Renderer::RetainForFrame");
    }
    if (!resource) {
        return Error{ErrorCode::InvalidArgument, "frame retirement requires a resource"}.WithContext("Renderer::RetainForFrame");
    }
    contexts_[currentIndex_].retained.push_back(std::move(resource));
    return {};
}

sparrow::Result<void> Renderer::InitializeMvpTriangle(IAssetReader& assetReader) {
    if (initializationError_) { return *initializationError_; }
    auto pass = TrianglePass::Create(*device_, assetReader, swapchain_->Description().format);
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
    if (state_ == RendererState::Failed) { return; }
    pendingExtent_ = extent;
    if (extent.width == 0 || extent.height == 0) {
        state_ = RendererState::PausedZeroExtent;
    } else {
        state_ = RendererState::RecreatePending;
    }
}

sparrow::Result<void> Renderer::Recreate() {
    if (frameOpen_ || state_ == RendererState::Failed) {
        return Error{ErrorCode::InvalidFrameState, "cannot recreate a swapchain with an open or failed frame"}
            .WithContext("Renderer::Recreate");
    }
    if (!swapchainFactory_) {
        return sparrow::Error{sparrow::ErrorCode::InvalidState, "no swapchain factory"}.WithContext("Renderer::Recreate");
    }
    if (auto drained = Drain(); !drained) {
        return drained.ErrorValue();
    }
    auto desc = swapchain_->Description();
    const auto oldFormat = desc.format;
    desc.extent = pendingExtent_;
    auto newSwapchain = swapchainFactory_(desc);
    if (!newSwapchain) {
        state_ = RendererState::Failed;
        return newSwapchain.ErrorValue();
    }
    swapchain_ = newSwapchain.Value();
    if (swapchain_ == nullptr) {
        state_ = RendererState::Failed;
        return Error{ErrorCode::InvalidHandle, "swapchain factory returned no swapchain"}.WithContext("Renderer::Recreate");
    }
    if (auto refreshed = RefreshPresentSemaphores(); !refreshed) {
        state_ = RendererState::Failed;
        return refreshed.ErrorValue();
    }
    const auto newFormat = swapchain_->Description().format;
    if (trianglePass_ && newFormat != oldFormat) {
        auto rebuild = trianglePass_->RecreatePipeline(newFormat);
        if (!rebuild) {
            state_ = RendererState::Failed;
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
    if (initializationError_) { return *initializationError_; }
    if (state_ == RendererState::Failed) {
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "renderer is in failed state"}.WithContext("Renderer::BeginFrame");
    }
    if (frameOpen_) {
        return sparrow::Error{sparrow::ErrorCode::InvalidFrameState, "a frame is already open"}.WithContext("Renderer::BeginFrame");
    }
    if (state_ == RendererState::PausedZeroExtent) {
        return BeginFrameResult{FrameStatus::Paused, std::nullopt};
    }
    if (state_ == RendererState::RecreatePending) {
        return BeginFrameResult{FrameStatus::NeedsRecreate, std::nullopt};
    }

    auto& context = contexts_[currentIndex_];

    if (auto retired = Retire(context); !retired) {
        return retired.ErrorValue();
    }

    const auto acquired = swapchain_->Acquire(context.imageAvailable.get());
    if (acquired.status == sparrow::rhi::AcquireStatus::OutOfDate) {
        state_ = RendererState::RecreatePending;
        return BeginFrameResult{FrameStatus::NeedsRecreate, std::nullopt};
    }
    context.acquirePending = acquired.status == rhi::AcquireStatus::Success || acquired.status == rhi::AcquireStatus::Suboptimal;
    if (!context.acquirePending || !acquired.imageIndex || *acquired.imageIndex >= renderFinished_.size()) {
        state_ = RendererState::Failed;
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "swapchain acquire failed"}.WithContext("Renderer::BeginFrame");
    }

    auto resetCommand = context.commandList->Reset();
    if (!resetCommand) {
        state_ = RendererState::Failed;
        return resetCommand.ErrorValue();
    }
    auto beginCommand = context.commandList->Begin();
    if (!beginCommand) {
        state_ = RendererState::Failed;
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
    if (!Owns(token)) {
        return Error{ErrorCode::InvalidFrameState, "invalid or stale frame token"}.WithContext("Renderer::EndFrame");
    }

    auto& context = contexts_[currentIndex_];
    const auto fail = [&](const Error& error) -> Result<FrameStatus> {
        frameOpen_ = false;
        token.Invalidate();
        state_ = RendererState::Failed;
        return error;
    };

    if (encode) {
        auto encodeResult = encode(*context.commandList, token.imageIndex_);
        if (!encodeResult) {
            return fail(encodeResult.ErrorValue());
        }
    }

    auto endCommand = context.commandList->End();
    if (!endCommand) {
        return fail(endCommand.ErrorValue());
    }

    sparrow::rhi::QueueSubmitDesc submitDesc;
    submitDesc.commandLists = {context.commandList.get()};
    submitDesc.waitSemaphores = {context.imageAvailable.get()};
    const auto* renderFinished = renderFinished_[token.imageIndex_].get();
    submitDesc.signalSemaphores = {renderFinished};
    submitDesc.completionFence = context.fence.get();

    if (context.fenceNeedsReset) {
        if (auto reset = context.fence->Reset(); !reset) { return fail(reset.ErrorValue()); }
        context.fenceNeedsReset = false;
    }

    auto submitResult = queue_->Submit(submitDesc);
    if (!submitResult) {
        return fail(submitResult.ErrorValue());
    }
    context.acquirePending = false;
    context.inFlight = true;

    const auto presentStatus = presentQueue_->Present(swapchain_, token.imageIndex_, renderFinished);

    frameOpen_ = false;
    token.Invalidate();
    generation_++;
    frameCount_++;
    currentIndex_ = (currentIndex_ + 1) % static_cast<std::uint32_t>(contexts_.size());

    if (presentStatus == sparrow::rhi::PresentStatus::Suboptimal || presentStatus == sparrow::rhi::PresentStatus::OutOfDate) {
        if (state_ != RendererState::PausedZeroExtent) { state_ = RendererState::RecreatePending; }
        return FrameStatus::NeedsRecreate;
    }
    if (presentStatus == sparrow::rhi::PresentStatus::Error) {
        state_ = RendererState::Failed;
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "present failed"}.WithContext("Renderer::EndFrame");
    }
    return FrameStatus::Rendered;
}

}  // namespace sparrow::renderer
