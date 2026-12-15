#pragma once

namespace sparrow::rhi {

// 队列接口：不可复制，公共头不包含任何具体 SDK 类型。
class IQueue {
public:
    IQueue(const IQueue&) = delete;
    IQueue& operator=(const IQueue&) = delete;

    virtual ~IQueue() = default;

protected:
    IQueue() = default;
};

}  // namespace sparrow::rhi
