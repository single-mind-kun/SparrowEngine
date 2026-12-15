#pragma once

#include <Sparrow/Foundation/Result.h>

namespace sparrow::rhi {

enum class CommandListState {
    Initial,
    Recording,
    Executable,
    Pending,
};

// 命令记录接口：只允许 Reset -> Begin -> Record -> End -> Submit 的合法转换。
class ICommandList {
public:
    ICommandList(const ICommandList&) = delete;
    ICommandList& operator=(const ICommandList&) = delete;

    virtual ~ICommandList() = default;

    virtual sparrow::Result<void> Reset() = 0;
    virtual sparrow::Result<void> Begin() = 0;
    virtual sparrow::Result<void> End() = 0;
    virtual CommandListState State() const = 0;

protected:
    ICommandList() = default;
};

}  // namespace sparrow::rhi
