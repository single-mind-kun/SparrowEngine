#pragma once

#include <Sparrow/Foundation/Result.h>
#include <Sparrow/RHI/RenderingCommands.h>
#include <Sparrow/RHI/ResourceBarrier.h>

#include <cstdint>
#include <vector>

namespace sparrow::rhi {

class IBuffer;
class IGraphicsPipeline;
class IResourceBindingSet;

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

    virtual sparrow::Result<void> BeginRendering(const RenderingTarget& target) = 0;
    virtual Result<void> BeginRendering(const RenderingDesc& desc) = 0;
    virtual sparrow::Result<void> EndRendering() = 0;
    virtual sparrow::Result<void> BindPipeline(const IGraphicsPipeline* pipeline) = 0;
    virtual Result<void> BindResourceSet(std::uint32_t index, const IResourceBindingSet& set,
        const std::vector<std::uint32_t>& dynamicOffsets) = 0;
    virtual sparrow::Result<void> BindVertexBuffer(std::uint32_t binding, const IBuffer* buffer, std::uint64_t offset) = 0;
    virtual sparrow::Result<void> Draw(std::uint32_t vertexCount, std::uint32_t instanceCount, std::uint32_t firstVertex, std::uint32_t firstInstance) = 0;
    virtual sparrow::Result<void> TransitionColorAttachment(void* image, bool toRender) = 0;
    // A batch describes simultaneous transitions. First uses are checked in submission order.
    virtual Result<void> Barrier(const ResourceBarrierBatch& batch) = 0;

protected:
    ICommandList() = default;
};

}  // namespace sparrow::rhi
