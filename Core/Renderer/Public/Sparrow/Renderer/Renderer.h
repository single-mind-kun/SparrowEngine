#pragma once

#include <Sparrow/Foundation/Result.h>
#include <Sparrow/RHI/CommandList.h>
#include <Sparrow/RHI/Device.h>
#include <Sparrow/RHI/Queue.h>
#include <Sparrow/RHI/Swapchain.h>
#include <Sparrow/Renderer/AssetReader.h>

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

namespace sparrow::renderer {

class TrianglePass;

enum class FrameStatus {
    Ready,
    Rendered,
    Paused,
    NeedsRecreate,
};

enum class RendererState {
    Active,
    PausedZeroExtent,
    RecreatePending,
    Failed,
};

using SwapchainFactory = std::function<sparrow::Result<sparrow::rhi::ISwapchain*>(const sparrow::rhi::SwapchainDesc&)>;

// 短生命周期帧令牌：不可复制、单次消费，带 generation 校验。
class FrameToken {
public:
    FrameToken() = default;
    FrameToken(const FrameToken&) = delete;
    FrameToken& operator=(const FrameToken&) = delete;
    FrameToken(FrameToken&& other) noexcept { *this = std::move(other); }
    FrameToken& operator=(FrameToken&& other) noexcept {
        if (this != &other) {
            rendererId_ = other.rendererId_;
            valid_ = other.valid_;
            contextIndex_ = other.contextIndex_;
            imageIndex_ = other.imageIndex_;
            generation_ = other.generation_;
            commandList_ = other.commandList_;
            other.valid_ = false;
        }
        return *this;
    }

    bool IsValid() const { return valid_; }
    std::uint32_t ImageIndex() const { return imageIndex_; }
    sparrow::rhi::ICommandList* CommandList() const { return valid_ ? commandList_ : nullptr; }

private:
    friend class Renderer;

    void Invalidate() { valid_ = false; }

    void* rendererId_ = nullptr;
    bool valid_ = false;
    std::uint32_t contextIndex_ = 0;
    std::uint32_t imageIndex_ = 0;
    std::uint64_t generation_ = 0;
    sparrow::rhi::ICommandList* commandList_ = nullptr;
};

struct BeginFrameResult {
    FrameStatus status = FrameStatus::Ready;
    std::optional<FrameToken> token;
};

using EncodeFn = std::function<sparrow::Result<void>(sparrow::rhi::ICommandList&, std::uint32_t imageIndex)>;

struct RendererConfig {
    std::uint32_t frameSlots = 2;
};

// Renderer 编排 Acquire、录制、提交与呈现。依赖对象须比 Renderer 晚释放。
class Renderer {
public:
    Renderer(sparrow::rhi::ISwapchain* swapchain, sparrow::rhi::IDevice* device, sparrow::rhi::IQueue* queue);
    ~Renderer();

    static Result<std::unique_ptr<Renderer>> Create(sparrow::rhi::ISwapchain* swapchain, sparrow::rhi::IDevice* device,
        sparrow::rhi::IQueue* graphicsQueue, const RendererConfig& config = {}, sparrow::rhi::IQueue* presentQueue = nullptr);

    sparrow::Result<BeginFrameResult> BeginFrame();
    sparrow::Result<FrameStatus> EndFrame(FrameToken&& token, EncodeFn encode);
    Result<void> RetainForFrame(const FrameToken& token, std::shared_ptr<const void> resource);

    sparrow::Result<void> InitializeMvpTriangle(IAssetReader& assetReader);
    sparrow::Result<FrameStatus> RenderFrame();

    void SetSwapchainFactory(SwapchainFactory factory);
    void OnFramebufferExtent(sparrow::rhi::Extent2D extent);
    sparrow::Result<void> Recreate();

    bool HasOpenFrame() const { return frameOpen_; }
    std::uint64_t FrameCount() const { return frameCount_; }
    RendererState State() const { return state_; }
    sparrow::rhi::Extent2D PendingExtent() const { return pendingExtent_; }
    std::uint64_t RecreateCount() const { return recreateCount_; }

private:
    struct FrameContext {
        std::unique_ptr<sparrow::rhi::ICommandList> commandList;
        std::unique_ptr<sparrow::rhi::IFence> fence;
        std::unique_ptr<sparrow::rhi::ISemaphore> imageAvailable;
        std::vector<std::shared_ptr<const void>> retained;
        bool inFlight = false;
        bool fenceNeedsReset = false;
        bool acquirePending = false;
    };

    Renderer(sparrow::rhi::ISwapchain* swapchain, sparrow::rhi::IDevice* device, sparrow::rhi::IQueue* graphicsQueue,
        sparrow::rhi::IQueue* presentQueue);
    Result<void> Initialize(const RendererConfig& config);
    Result<void> RefreshPresentSemaphores();
    Result<void> Retire(FrameContext& context);
    Result<void> Drain();
    bool Owns(const FrameToken& token) const;

    sparrow::rhi::ISwapchain* swapchain_;
    sparrow::rhi::IDevice* device_;
    sparrow::rhi::IQueue* queue_;
    sparrow::rhi::IQueue* presentQueue_;
    std::vector<FrameContext> contexts_;
    std::vector<std::unique_ptr<sparrow::rhi::ISemaphore>> renderFinished_;
    std::uint32_t currentIndex_ = 0;
    std::uint64_t generation_ = 0;
    std::uint64_t frameCount_ = 0;
    bool frameOpen_ = false;
    std::optional<Error> initializationError_;
    std::unique_ptr<TrianglePass> trianglePass_;
    SwapchainFactory swapchainFactory_;
    RendererState state_ = RendererState::Active;
    sparrow::rhi::Extent2D pendingExtent_{};
    std::uint64_t recreateCount_ = 0;
};

}  // namespace sparrow::renderer
