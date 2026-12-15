#pragma once

#include <Sparrow/Foundation/Result.h>
#include <Sparrow/RHI/QueueSubmit.h>
#include <Sparrow/RHI/Swapchain.h>

namespace sparrow::rhi {

// 队列接口：不可复制，公共头不包含任何具体 SDK 类型。
class IQueue {
public:
    IQueue(const IQueue&) = delete;
    IQueue& operator=(const IQueue&) = delete;

    virtual ~IQueue() = default;

    // 等待队列中所有已提交工作完成；所属设备销毁后返回 InvalidState。
    virtual sparrow::Result<void> WaitIdle() = 0;

    // 提交命令列表与同步对象。
    virtual sparrow::Result<void> Submit(const QueueSubmitDesc& desc) = 0;

    // 呈现一帧。
    virtual PresentStatus Present(const ISwapchain* swapchain, std::uint32_t imageIndex, const ISemaphore* waitSemaphore) = 0;

protected:
    IQueue() = default;
};

}  // namespace sparrow::rhi
