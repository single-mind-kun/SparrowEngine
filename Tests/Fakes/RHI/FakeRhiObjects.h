#pragma once

#include <Sparrow/RHI/Buffer.h>
#include <Sparrow/RHI/CommandList.h>
#include <Sparrow/RHI/Queue.h>
#include <Sparrow/RHI/QueueSubmit.h>
#include <Sparrow/RHI/Synchronization.h>

#include <cstdint>
#include <cstring>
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
        if (state_ != sparrow::rhi::CommandListState::Recording) {
            return sparrow::Error{sparrow::ErrorCode::InvalidState, "command list is not recording"}.WithContext("FakeCommandList::End");
        }
        state_ = sparrow::rhi::CommandListState::Executable;
        return {};
    }

    sparrow::rhi::CommandListState State() const override { return state_; }

    void MarkPending() { state_ = sparrow::rhi::CommandListState::Pending; }
    void MarkExecutable() { state_ = sparrow::rhi::CommandListState::Executable; }

private:
    sparrow::rhi::CommandListState state_ = sparrow::rhi::CommandListState::Initial;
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

class FakeBuffer : public FakeRhiObject, public sparrow::rhi::IBuffer {
public:
    FakeBuffer(std::uint64_t owner, sparrow::rhi::BufferDesc desc)
        : FakeRhiObject(owner), desc_(desc), bytes_(desc.size, std::byte{0}) {}

    std::uint64_t Size() const override { return desc_.size; }
    sparrow::rhi::BufferUsage Usage() const override { return desc_.usage; }

    sparrow::Result<void> Upload(std::uint64_t offset, const std::byte* data, std::uint64_t size) override {
        if (!valid_) {
            return sparrow::Error{sparrow::ErrorCode::InvalidHandle, "buffer is destroyed"}.WithContext("FakeBuffer::Upload");
        }
        if (offset > desc_.size || size > desc_.size - offset) {
            return sparrow::Error{sparrow::ErrorCode::OutOfRange, "upload out of range"}.WithContext("FakeBuffer::Upload");
        }
        std::memcpy(bytes_.data() + offset, data, size);
        return {};
    }

    const std::vector<std::byte>& Bytes() const { return bytes_; }
    void Invalidate() { valid_ = false; }

private:
    sparrow::rhi::BufferDesc desc_;
    std::vector<std::byte> bytes_;
    bool valid_ = true;
};

class FakeQueue : public FakeRhiObject, public sparrow::rhi::IQueue {
public:
    explicit FakeQueue(std::uint64_t owner) : FakeRhiObject(owner) {}

    sparrow::Result<void> WaitIdle() override { return {}; }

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
