#pragma once

#include <Sparrow/Foundation/Result.h>

#include <cstdint>

namespace sparrow::rhi {

enum class FenceWaitStatus {
    Success,
    Timeout,
    Error,
};

// 完成 Fence：带超时等待、状态查询与显式重置。
class IFence {
public:
    IFence(const IFence&) = delete;
    IFence& operator=(const IFence&) = delete;

    virtual ~IFence() = default;

    virtual FenceWaitStatus Wait(std::uint64_t timeoutNs) = 0;
    virtual bool IsSignaled() const = 0;
    virtual sparrow::Result<void> Reset() = 0;
    virtual bool IsValid() const = 0;

protected:
    IFence() = default;
};

// 二进制 Semaphore：仅用于 Queue 间 GPU 同步，不提供 CPU wait。
class ISemaphore {
public:
    ISemaphore(const ISemaphore&) = delete;
    ISemaphore& operator=(const ISemaphore&) = delete;

    virtual ~ISemaphore() = default;

protected:
    ISemaphore() = default;
};

}  // namespace sparrow::rhi
