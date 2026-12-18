#pragma once

#include <Sparrow/Foundation/Result.h>

#include <Sparrow/RHI/CommandList.h>
#include <Sparrow/RHI/Synchronization.h>

#include <vector>

namespace sparrow::rhi {

// 一次 Queue 提交的完整描述。
struct QueueSubmitDesc {
    std::vector<const ICommandList*> commandLists;
    std::vector<const ISemaphore*> waitSemaphores;
    std::vector<const ISemaphore*> signalSemaphores;
    IFence* completionFence = nullptr;
};

// 无命令的提交可以消费等待信号。完全没有命令或等待的批次无效。
inline sparrow::Result<void> ValidateQueueSubmit(const QueueSubmitDesc& desc) {
    if (desc.commandLists.empty() && desc.waitSemaphores.empty()) {
        return sparrow::Error{sparrow::ErrorCode::InvalidArgument, "empty command batch"}.WithContext("ValidateQueueSubmit");
    }
    for (const ICommandList* command : desc.commandLists) {
        if (command == nullptr) {
            return sparrow::Error{sparrow::ErrorCode::InvalidHandle, "null command list"}.WithContext("ValidateQueueSubmit");
        }
        if (command->State() != CommandListState::Executable) {
            return sparrow::Error{sparrow::ErrorCode::InvalidState, "command list is not executable"}.WithContext("ValidateQueueSubmit");
        }
    }
    for (const ISemaphore* semaphore : desc.waitSemaphores) {
        if (semaphore == nullptr) {
            return sparrow::Error{sparrow::ErrorCode::InvalidHandle, "null wait semaphore"}.WithContext("ValidateQueueSubmit");
        }
    }
    for (const ISemaphore* semaphore : desc.signalSemaphores) {
        if (semaphore == nullptr) {
            return sparrow::Error{sparrow::ErrorCode::InvalidHandle, "null signal semaphore"}.WithContext("ValidateQueueSubmit");
        }
    }
    return {};
}

}  // namespace sparrow::rhi
