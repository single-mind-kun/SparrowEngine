#pragma once

#include <Sparrow/RHI/Buffer.h>
#include <Sparrow/RHI/CommandList.h>
#include <Sparrow/RHI/GraphicsPipeline.h>
#include <Sparrow/RHI/Queue.h>
#include <Sparrow/RHI/QueueSubmit.h>
#include <Sparrow/RHI/ShaderModule.h>
#include <Sparrow/RHI/Synchronization.h>

#include <cstdint>
#include <cstring>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace sparrow::test {

// 所有 Fake RHI 对象共享一个 owner id，用于跨设备同步对象校验。
class FakeRhiObject {
public:
    explicit FakeRhiObject(std::uint64_t owner) : owner_(owner) {}
    std::uint64_t OwnerId() const { return owner_; }

private:
    std::uint64_t owner_;
};

class FakeCommandList : public FakeRhiObject, public sparrow::rhi::ICommandList {
public:
    explicit FakeCommandList(std::uint64_t owner) : FakeRhiObject(owner) {}

    sparrow::Result<void> Reset() override {
        if (state_ == sparrow::rhi::CommandListState::Recording || state_ == sparrow::rhi::CommandListState::Pending) {
            return sparrow::Error{sparrow::ErrorCode::InvalidState, "cannot reset a recording or pending command list"}.WithContext("FakeCommandList::Reset");
        }
        state_ = sparrow::rhi::CommandListState::Initial;
        boundFormats_.reset();
        return {};
    }

    sparrow::Result<void> Begin() override {
        if (state_ != sparrow::rhi::CommandListState::Initial) {
            return sparrow::Error{sparrow::ErrorCode::InvalidState, "command list is not in initial state"}.WithContext("FakeCommandList::Begin");
        }
        state_ = sparrow::rhi::CommandListState::Recording;
        return {};
    }

    sparrow::Result<void> End() override {
        if (state_ != sparrow::rhi::CommandListState::Recording || insideRendering_) {
            return sparrow::Error{sparrow::ErrorCode::InvalidState, "not recording or still rendering"}.WithContext("FakeCommandList::End");
        }
        state_ = sparrow::rhi::CommandListState::Executable;
        return {};
    }

    sparrow::rhi::CommandListState State() const override { return state_; }

    sparrow::Result<void> BeginRendering(const sparrow::rhi::RenderingTarget&) override {
        if (state_ != sparrow::rhi::CommandListState::Recording || insideRendering_) {
            return sparrow::Error{sparrow::ErrorCode::InvalidState, "not recording or already rendering"}.WithContext("FakeCommandList::BeginRendering");
        }
        events_.push_back("BeginRendering");
        insideRendering_ = true;
        return {};
    }

    Result<void> BeginRendering(const rhi::RenderingDesc& desc) override {
        if (state_ != rhi::CommandListState::Recording || insideRendering_) {
            return Error{ErrorCode::InvalidState, "not recording or already rendering"}.WithContext("FakeCommandList::BeginRendering");
        }
        auto formats = rhi::ValidateRenderingDesc(desc);
        if (!formats) {
            return formats.ErrorValue();
        }
        for (const auto& color : desc.colors) {
            if (!Owns(color.view)) {
                return Error{ErrorCode::InvalidHandle, "foreign color attachment"}.WithContext("FakeCommandList::BeginRendering");
            }
        }
        if (desc.depth && !Owns(desc.depth->view)) {
            return Error{ErrorCode::InvalidHandle, "foreign depth attachment"}.WithContext("FakeCommandList::BeginRendering");
        }
        activeFormats_ = std::move(formats).Value();
        events_.push_back("BeginRendering");
        insideRendering_ = true;
        return {};
    }

    sparrow::Result<void> EndRendering() override {
        if (state_ != sparrow::rhi::CommandListState::Recording || !insideRendering_) {
            return sparrow::Error{sparrow::ErrorCode::InvalidState, "not rendering"}.WithContext("FakeCommandList::EndRendering");
        }
        events_.push_back("EndRendering");
        insideRendering_ = false;
        activeFormats_.reset();
        return {};
    }

    sparrow::Result<void> BindPipeline(const sparrow::rhi::IGraphicsPipeline* pipeline) override {
        if (state_ != sparrow::rhi::CommandListState::Recording) {
            return sparrow::Error{sparrow::ErrorCode::InvalidState, "not recording"}.WithContext("FakeCommandList::BindPipeline");
        }
        const auto* object = dynamic_cast<const FakeRhiObject*>(pipeline);
        if (object == nullptr || object->OwnerId() != OwnerId()) {
            return sparrow::Error{sparrow::ErrorCode::InvalidHandle, "foreign pipeline"}.WithContext("FakeCommandList::BindPipeline");
        }
        if (activeFormats_ && *activeFormats_ != pipeline->Formats()) {
            return Error{ErrorCode::InvalidPipelineDescription, "pipeline attachment formats do not match"}
                .WithContext("FakeCommandList::BindPipeline");
        }
        boundFormats_ = pipeline->Formats();
        events_.push_back("BindPipeline");
        return {};
    }

    sparrow::Result<void> BindVertexBuffer(std::uint32_t, const sparrow::rhi::IBuffer* buffer, std::uint64_t) override {
        if (state_ != sparrow::rhi::CommandListState::Recording) {
            return sparrow::Error{sparrow::ErrorCode::InvalidState, "not recording"}.WithContext("FakeCommandList::BindVertexBuffer");
        }
        const auto* object = dynamic_cast<const FakeRhiObject*>(buffer);
        if (object == nullptr || object->OwnerId() != OwnerId()) {
            return sparrow::Error{sparrow::ErrorCode::InvalidHandle, "foreign buffer"}.WithContext("FakeCommandList::BindVertexBuffer");
        }
        events_.push_back("BindVertexBuffer");
        return {};
    }

    sparrow::Result<void> Draw(std::uint32_t vertexCount, std::uint32_t instanceCount, std::uint32_t, std::uint32_t) override {
        if (state_ != sparrow::rhi::CommandListState::Recording || !insideRendering_) {
            return sparrow::Error{sparrow::ErrorCode::InvalidState, "draw outside rendering"}.WithContext("FakeCommandList::Draw");
        }
        if (activeFormats_ && (!boundFormats_ || *activeFormats_ != *boundFormats_)) {
            return Error{ErrorCode::InvalidPipelineDescription, "draw requires a pipeline with matching attachment formats"}
                .WithContext("FakeCommandList::Draw");
        }
        events_.push_back("Draw:" + std::to_string(vertexCount) + ":" + std::to_string(instanceCount));
        return {};
    }

    sparrow::Result<void> TransitionColorAttachment(void*, bool) override {
        if (state_ != sparrow::rhi::CommandListState::Recording) {
            return sparrow::Error{sparrow::ErrorCode::InvalidState, "not recording"}.WithContext("FakeCommandList::TransitionColorAttachment");
        }
        events_.push_back("TransitionColorAttachment");
        return {};
    }

    const std::vector<std::string>& Events() const { return events_; }

    void MarkPending() { state_ = sparrow::rhi::CommandListState::Pending; }
    void MarkExecutable() { state_ = sparrow::rhi::CommandListState::Executable; }

private:
    bool Owns(const rhi::ITextureView* view) const {
        const auto* object = dynamic_cast<const FakeRhiObject*>(view);
        return object != nullptr && object->OwnerId() == OwnerId();
    }

    sparrow::rhi::CommandListState state_ = sparrow::rhi::CommandListState::Initial;
    bool insideRendering_ = false;
    std::optional<rhi::AttachmentFormats> activeFormats_;
    std::optional<rhi::AttachmentFormats> boundFormats_;
    std::vector<std::string> events_;
};

class FakeFence : public FakeRhiObject, public sparrow::rhi::IFence {
public:
    explicit FakeFence(std::uint64_t owner) : FakeRhiObject(owner) {}

    sparrow::rhi::FenceWaitStatus Wait(std::uint64_t) override {
        if (signaled_) {
            for (auto* command : commands_) {
                command->MarkExecutable();
            }
            commands_.clear();
            return sparrow::rhi::FenceWaitStatus::Success;
        }
        return waitResult;
    }

    bool IsSignaled() const override { return signaled_; }

    sparrow::Result<void> Reset() override {
        if (!signaled_) {
            return sparrow::Error{sparrow::ErrorCode::InvalidState, "cannot reset an unsignaled fence"}.WithContext("FakeFence::Reset");
        }
        signaled_ = false;
        return {};
    }

    bool IsValid() const override { return valid_; }

    void Signal() { signaled_ = true; }
    void Invalidate() { valid_ = false; }
    void Associate(FakeCommandList* command) { commands_.push_back(command); }

    sparrow::rhi::FenceWaitStatus waitResult = sparrow::rhi::FenceWaitStatus::Timeout;
    bool valid_ = true;

private:
    bool signaled_ = false;
    std::vector<FakeCommandList*> commands_;
};

class FakeSemaphore : public FakeRhiObject, public sparrow::rhi::ISemaphore {
public:
    explicit FakeSemaphore(std::uint64_t owner) : FakeRhiObject(owner) {}
};

class FakeSwapchain : public sparrow::rhi::ISwapchain {
public:
    sparrow::rhi::AcquireResult Acquire(const sparrow::rhi::ISemaphore*) override {
        sparrow::rhi::AcquireResult result;
        result.status = acquireStatus;
        if (acquireStatus == sparrow::rhi::AcquireStatus::Success || acquireStatus == sparrow::rhi::AcquireStatus::Suboptimal) {
            result.imageIndex = acquireIndex;
        }
        return result;
    }
    std::uint32_t ImageCount() const override { return 2; }
    void* ColorView(std::uint32_t) const override { return colorView; }
    void* ColorImage(std::uint32_t) const override { return colorImage; }
    sparrow::rhi::Extent2D Extent() const override { return extent; }
    const sparrow::rhi::SwapchainDesc& Description() const override { return description; }

    sparrow::rhi::AcquireStatus acquireStatus = sparrow::rhi::AcquireStatus::Success;
    std::uint32_t acquireIndex = 0;
    void* colorView = reinterpret_cast<void*>(0x1);
    void* colorImage = reinterpret_cast<void*>(0x2);
    sparrow::rhi::Extent2D extent{800, 600};
    sparrow::rhi::SwapchainDesc description{sparrow::rhi::ColorFormat::Bgra8Srgb, sparrow::rhi::PresentMode::Fifo, {800, 600}, 2};
};

class FakeShaderModule : public FakeRhiObject, public sparrow::rhi::IShaderModule {
public:
    explicit FakeShaderModule(std::uint64_t owner) : FakeRhiObject(owner) {}
    bool IsValid() const override { return valid_; }
    void Invalidate() { valid_ = false; }

private:
    bool valid_ = true;
};

class FakeGraphicsPipeline : public FakeRhiObject, public sparrow::rhi::IGraphicsPipeline {
public:
    FakeGraphicsPipeline(std::uint64_t owner, rhi::AttachmentFormats formats,
        std::vector<std::shared_ptr<const rhi::BindingLayoutDesc>> layouts)
        : FakeRhiObject(owner), formats_(std::move(formats)), layouts_(std::move(layouts)) {}
    const rhi::AttachmentFormats& Formats() const override { return formats_; }
    const rhi::BindingLayoutDesc* SetLayout(std::size_t set) const override {
        return set < layouts_.size() ? layouts_[set].get() : nullptr;
    }

private:
    rhi::AttachmentFormats formats_;
    std::vector<std::shared_ptr<const rhi::BindingLayoutDesc>> layouts_;
};

class FakeBuffer : public FakeRhiObject, public sparrow::rhi::IBuffer {
public:
    FakeBuffer(std::uint64_t owner, sparrow::rhi::BufferDesc desc)
        : FakeRhiObject(owner), desc_(desc),
          bytes_(std::make_shared<std::vector<std::byte>>(desc.size, std::byte{0})) {}

    std::uint64_t Size() const override { return desc_.size; }
    sparrow::rhi::BufferUsage Usage() const override { return desc_.usage; }

    sparrow::Result<void> Upload(std::uint64_t offset, const std::byte* data, std::uint64_t size) override {
        if (!valid_) {
            return sparrow::Error{sparrow::ErrorCode::InvalidHandle, "buffer is destroyed"}.WithContext("FakeBuffer::Upload");
        }
        if (offset > desc_.size || size > desc_.size - offset) {
            return sparrow::Error{sparrow::ErrorCode::OutOfRange, "upload out of range"}.WithContext("FakeBuffer::Upload");
        }
        std::memcpy(bytes_->data() + offset, data, size);
        return {};
    }

    const std::vector<std::byte>& Bytes() const { return *bytes_; }
    std::shared_ptr<const std::vector<std::byte>> RetainStorage() const { return bytes_; }
    bool IsValid() const { return valid_; }
    void Invalidate() { valid_ = false; }

private:
    sparrow::rhi::BufferDesc desc_;
    std::shared_ptr<std::vector<std::byte>> bytes_;
    bool valid_ = true;
};

class FakeQueue : public FakeRhiObject, public sparrow::rhi::IQueue {
public:
    explicit FakeQueue(std::uint64_t owner) : FakeRhiObject(owner) {}

    sparrow::Result<void> WaitIdle() override { return {}; }

    sparrow::rhi::PresentStatus Present(const sparrow::rhi::ISwapchain*, std::uint32_t, const sparrow::rhi::ISemaphore*) override {
        return presentStatus;
    }

    sparrow::rhi::PresentStatus presentStatus = sparrow::rhi::PresentStatus::Success;

    sparrow::Result<void> Submit(const sparrow::rhi::QueueSubmitDesc& desc) override {
        auto validation = sparrow::rhi::ValidateQueueSubmit(desc);
        if (!validation) {
            return validation.ErrorValue();
        }

        if (!SameOwner(desc)) {
            return sparrow::Error{sparrow::ErrorCode::InvalidHandle, "submit references foreign objects"}.WithContext("FakeQueue::Submit");
        }

        for (const auto* command : desc.commandLists) {
            auto* fakeCommand = const_cast<FakeCommandList*>(static_cast<const FakeCommandList*>(command));
            fakeCommand->MarkPending();
            if (desc.completionFence != nullptr) {
                static_cast<FakeFence*>(desc.completionFence)->Associate(fakeCommand);
            }
        }
        if (desc.completionFence != nullptr) {
            static_cast<FakeFence*>(desc.completionFence)->Signal();
        }
        return {};
    }

private:
    bool SameOwner(const sparrow::rhi::QueueSubmitDesc& desc) const {
        for (const auto* command : desc.commandLists) {
            const auto* object = dynamic_cast<const FakeRhiObject*>(command);
            if (object == nullptr || object->OwnerId() != OwnerId()) {
                return false;
            }
        }
        for (const auto* semaphore : desc.waitSemaphores) {
            const auto* object = dynamic_cast<const FakeRhiObject*>(semaphore);
            if (object == nullptr || object->OwnerId() != OwnerId()) {
                return false;
            }
        }
        for (const auto* semaphore : desc.signalSemaphores) {
            const auto* object = dynamic_cast<const FakeRhiObject*>(semaphore);
            if (object == nullptr || object->OwnerId() != OwnerId()) {
                return false;
            }
        }
        return true;
    }
};

}  // namespace sparrow::test
