#include "DeviceSelector.h"
#include "VulkanBackend.h"
#include "VulkanTexture.h"

#include <Sparrow/Foundation/Log.h>
#include <Sparrow/Platform/WindowBackend.h>
#include <Sparrow/Platform/WindowFactory.h>
#include <Sparrow/RHI/Synchronization.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <string_view>
#include <vector>

namespace {

using namespace sparrow::rhi;
using namespace sparrow::vulkan;

class PixelReadback {
public:
    explicit PixelReadback(VkDevice device) : device_(device) {}
    ~PixelReadback() {
        if (buffer_ != VK_NULL_HANDLE) { vkDestroyBuffer(device_, buffer_, nullptr); }
        if (memory_ != VK_NULL_HANDLE) { vkFreeMemory(device_, memory_, nullptr); }
    }

    sparrow::Result<void> Initialize(VkPhysicalDevice adapter) {
        VkBufferCreateInfo buffer{};
        buffer.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        buffer.size = 4;
        buffer.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        buffer.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        if (vkCreateBuffer(device_, &buffer, nullptr, &buffer_) != VK_SUCCESS) {
            return sparrow::Error{sparrow::ErrorCode::BackendFailure, "cannot create pixel readback buffer"};
        }

        VkMemoryRequirements requirements{};
        vkGetBufferMemoryRequirements(device_, buffer_, &requirements);
        VkPhysicalDeviceMemoryProperties properties{};
        vkGetPhysicalDeviceMemoryProperties(adapter, &properties);
        constexpr VkMemoryPropertyFlags required = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
        for (std::uint32_t type = 0; type < properties.memoryTypeCount; ++type) {
            if ((requirements.memoryTypeBits & (1u << type)) == 0 || (properties.memoryTypes[type].propertyFlags & required) != required) {
                continue;
            }
            VkMemoryAllocateInfo allocation{};
            allocation.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
            allocation.allocationSize = requirements.size;
            allocation.memoryTypeIndex = type;
            if (vkAllocateMemory(device_, &allocation, nullptr, &memory_) != VK_SUCCESS ||
                vkBindBufferMemory(device_, buffer_, memory_, 0) != VK_SUCCESS) {
                return sparrow::Error{sparrow::ErrorCode::BackendFailure, "cannot bind pixel readback memory"};
            }
            return {};
        }
        return sparrow::Error{sparrow::ErrorCode::NoCompatibleMemoryType, "no coherent memory for pixel readback"};
    }

    void Record(VkCommandBuffer command, VkImage source) const {
        VkBufferImageCopy copy{};
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        copy.imageOffset = {16, 8, 0};
        copy.imageExtent = {1, 1, 1};
        vkCmdCopyImageToBuffer(command, source, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, buffer_, 1, &copy);

        VkBufferMemoryBarrier2 barrier{};
        barrier.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2;
        barrier.srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
        barrier.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        barrier.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT;
        barrier.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
        barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.buffer = buffer_;
        barrier.size = VK_WHOLE_SIZE;
        VkDependencyInfo dependency{};
        dependency.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
        dependency.bufferMemoryBarrierCount = 1;
        dependency.pBufferMemoryBarriers = &barrier;
        vkCmdPipelineBarrier2(command, &dependency);
    }

    sparrow::Result<void> Verify() const {
        void* mapped = nullptr;
        if (vkMapMemory(device_, memory_, 0, 4, 0, &mapped) != VK_SUCCESS) {
            return sparrow::Error{sparrow::ErrorCode::BackendFailure, "cannot map pixel readback"};
        }
        const auto* pixel = static_cast<const std::uint8_t*>(mapped);
        const std::array<int, 4> actual{pixel[0], pixel[1], pixel[2], pixel[3]};
        vkUnmapMemory(device_, memory_);
        constexpr std::array<int, 4> expected{32, 32, 24, 255};
        for (std::size_t channel = 0; channel < expected.size(); ++channel) {
            if (std::abs(actual[channel] - expected[channel]) > 1) {
                std::fprintf(stderr, "upload shader pixel: (%d, %d, %d, %d)\n", actual[0], actual[1], actual[2], actual[3]);
                return sparrow::Error{sparrow::ErrorCode::BackendFailure, "uploaded data produced an unexpected shader pixel"};
            }
        }
        return {};
    }

private:
    VkDevice device_;
    VkBuffer buffer_ = VK_NULL_HANDLE;
    VkDeviceMemory memory_ = VK_NULL_HANDLE;
};

std::vector<std::byte> ReadShader(const char* path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file || file.tellg() <= 0) {
        return {};
    }
    std::vector<std::byte> code(static_cast<std::size_t>(file.tellg()));
    file.seekg(0);
    if (!file.read(reinterpret_cast<char*>(code.data()), static_cast<std::streamsize>(code.size()))) {
        return {};
    }
    return code;
}

sparrow::Result<void> Draw(VulkanDevice& device, VkPhysicalDevice adapter, std::uint32_t dynamicOffset,
    const std::vector<std::byte>& vertCode, const std::vector<std::byte>& fragCode, bool stagedUpload) {
    auto vertex = device.CreateShaderModule({ShaderStage::Vertex, vertCode.data(), vertCode.size()});
    auto fragment = device.CreateShaderModule({ShaderStage::Fragment, fragCode.data(), fragCode.size()});
    if (!vertex) { return vertex.ErrorValue(); }
    if (!fragment) { return fragment.ErrorValue(); }

    BindingLayoutDesc layoutDesc{{
        {0, BindingKind::ConstantBuffer, 1, ShaderVisibility::Fragment, true},
        {1, BindingKind::Sampler, 1, ShaderVisibility::Fragment},
        {2, BindingKind::SampledTexture, 1, ShaderVisibility::Fragment},
    }};
    auto layout = device.CreateBindingLayout(layoutDesc);
    if (!layout) { return layout.ErrorValue(); }
    GraphicsPipelineDesc pipelineDesc;
    pipelineDesc.vertex = vertex.Value().get();
    pipelineDesc.fragment = fragment.Value().get();
    pipelineDesc.colorFormats = {TextureFormat::Rgba8Unorm};
    pipelineDesc.setLayouts = {layout.Value().get()};
    auto pipeline = device.CreateGraphicsPipeline(pipelineDesc);
    if (!pipeline) { return pipeline.ErrorValue(); }

    constexpr std::array<float, 4> tint{0.25f, 0.5f, 0.75f, 1.0f};
    auto buffer = device.CreateBuffer({static_cast<std::uint64_t>(dynamicOffset) + sizeof(tint),
        stagedUpload ? BufferUsage::Constant | BufferUsage::CopyDst : BufferUsage::Constant,
        stagedUpload ? MemoryAccess::GpuOnly : MemoryAccess::CpuToGpu});
    if (!buffer) { return buffer.ErrorValue(); }
    auto constants = device.CreateResourceView(*buffer.Value(), {ResourceViewType::ConstantBuffer, 0, sizeof(tint)});
    auto texture = device.CreateTexture({
        TextureDimension::Texture2D, TextureFormat::Rgba8Unorm, TextureUsage::Sampled | TextureUsage::CopyDst, {1, 1, 1}
    });
    auto target = device.CreateTexture({
        TextureDimension::Texture2D, TextureFormat::Rgba8Unorm,
        stagedUpload ? TextureUsage::ColorAttachment | TextureUsage::CopySrc : TextureUsage::ColorAttachment, {32, 16, 1}
    });
    if (!constants) { return constants.ErrorValue(); }
    if (!texture) { return texture.ErrorValue(); }
    if (!target) { return target.ErrorValue(); }

    PixelReadback readback(device.Handle());
    auto queue = device.CreateVulkanGraphicsQueue();
    const auto* tintBytes = reinterpret_cast<const std::byte*>(tint.data());
    if (stagedUpload) {
        if (auto initialized = readback.Initialize(adapter); !initialized) { return initialized.ErrorValue(); }
        auto uploads = device.CreateUploadQueue();
        if (!uploads) { return uploads.ErrorValue(); }
        constexpr std::array<std::byte, 4> texel{std::byte{128}, std::byte{64}, std::byte{32}, std::byte{255}};
        const TextureUploadRegion region{0, 0, 0, 0, 0, {1, 1, 1}, texel.size()};
        if (auto result = uploads.Value()->EnqueueBuffer(*buffer.Value(), dynamicOffset, tintBytes, sizeof(tint)); !result) {
            return result.ErrorValue();
        }
        if (auto result = uploads.Value()->EnqueueTexture(*texture.Value(), region, texel.data(), texel.size()); !result) {
            return result.ErrorValue();
        }
        auto ticket = uploads.Value()->Submit();
        if (!ticket) { return ticket.ErrorValue(); }
        if (auto waited = queue->WaitIdle(); !waited) { return waited.ErrorValue(); }
        auto completed = uploads.Value()->Poll(ticket.Value());
        if (!completed || !completed.Value()) {
            return sparrow::Error{sparrow::ErrorCode::BackendFailure, "resource upload ticket did not complete"};
        }
    } else if (auto uploaded = buffer.Value()->Upload(dynamicOffset, tintBytes, sizeof(tint)); !uploaded) {
        return uploaded.ErrorValue();
    }
    auto imageView = device.CreateTextureView(*texture.Value(), {});
    auto colorView = device.CreateTextureView(*target.Value(), {});
    auto sampler = device.CreateSampler({});
    if (!imageView) { return imageView.ErrorValue(); }
    if (!colorView) { return colorView.ErrorValue(); }
    if (!sampler) { return sampler.ErrorValue(); }
    auto sampled = device.CreateResourceView(*imageView.Value(), ResourceViewType::SampledTexture);
    if (!sampled) { return sampled.ErrorValue(); }
    auto descriptors = device.CreateResourceBindingSet({
        layout.Value().get(), {{2, 0, sampled.Value().get(), nullptr}, {0, 0, constants.Value().get(), nullptr},
            {1, 0, nullptr, sampler.Value().get()}}
    });
    if (!descriptors) { return descriptors.ErrorValue(); }

    auto list = device.CreateCommandList();
    auto fence = device.CreateFence();
    if (!list) { return list.ErrorValue(); }
    if (!fence) { return fence.ErrorValue(); }
    auto& command = *list.Value();
    if (auto result = command.Begin(); !result) { return result.ErrorValue(); }
    const auto native = static_cast<VulkanCommandList&>(command).Handle();
    const auto image = static_cast<const VulkanTexture&>(*texture.Value()).Handle();
    ResourceBarrierBatch ready;
    if (stagedUpload) {
        ready.buffers.push_back({buffer.Value().get(), ResourceState::CopyDst, ResourceState::ConstantRead});
        ready.textures.push_back({texture.Value().get(), {}, ResourceState::ShaderRead, ResourceState::ShaderRead});
    } else {
        if (auto result = command.Barrier({{}, {{texture.Value().get(), {}, ResourceState::Undefined, ResourceState::CopyDst}}, {}});
            !result) { return result.ErrorValue(); }
        const VkClearColorValue white{{1.0f, 1.0f, 1.0f, 1.0f}};
        const VkImageSubresourceRange range{VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        vkCmdClearColorImage(native, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &white, 1, &range);
        ready.textures.push_back({texture.Value().get(), {}, ResourceState::CopyDst, ResourceState::ShaderRead});
    }
    ready.textures.push_back({target.Value().get(), {}, ResourceState::Undefined, ResourceState::ColorAttachment});
    if (auto result = command.Barrier(ready); !result) {
        return result.ErrorValue();
    }

    RenderingDesc rendering;
    rendering.extent = {32, 16};
    rendering.colors = {{colorView.Value().get()}};
    if (auto result = command.BeginRendering(rendering); !result) { return result.ErrorValue(); }
    if (auto result = command.BindPipeline(pipeline.Value().get()); !result) { return result.ErrorValue(); }
    if (auto result = command.BindResourceSet(0, *descriptors.Value(), {dynamicOffset}); !result) { return result.ErrorValue(); }
    if (auto result = command.Draw(3, 1, 0, 0); !result) { return result.ErrorValue(); }
    if (auto result = command.EndRendering(); !result) { return result.ErrorValue(); }
    if (stagedUpload) {
        if (auto result = command.Barrier({{}, {{target.Value().get(), {}, ResourceState::ColorAttachment, ResourceState::CopySrc}}, {}});
            !result) { return result.ErrorValue(); }
        readback.Record(native, static_cast<const VulkanTexture&>(*target.Value()).Handle());
    }
    if (auto result = command.End(); !result) { return result.ErrorValue(); }

    descriptors.Value().reset();
    constants.Value().reset();
    buffer.Value().reset();
    sampler.Value().reset();
    sampled.Value().reset();
    imageView.Value().reset();
    texture.Value().reset();
    QueueSubmitDesc submit;
    submit.commandLists = {&command};
    submit.completionFence = fence.Value().get();
    if (auto result = queue->Submit(submit); !result) { return result.ErrorValue(); }
    if (fence.Value()->Wait(std::numeric_limits<std::uint64_t>::max()) != FenceWaitStatus::Success) {
        (void)queue->WaitIdle();
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "descriptor draw did not complete"};
    }
    if (stagedUpload) {
        if (auto verified = readback.Verify(); !verified) { return verified.ErrorValue(); }
    }
    return command.Reset();
}

}  // namespace

int main(int argc, char** argv) {
    const bool stagedUpload = argc == 4 && std::string_view(argv[3]) == "--upload-readback";
    if (argc != 3 && !stagedUpload) { return 2; }
    const auto vertex = ReadShader(argv[1]);
    const auto fragment = ReadShader(argv[2]);
    if (vertex.empty() || fragment.empty()) { return 2; }
    sparrow::SetLogSink([](const sparrow::LogRecord& record) { std::fprintf(stderr, "%s\n", record.message.c_str()); });
    sparrow::SetMinimumLogLevel(sparrow::LogLevel::Warning);
    sparrow::platform::RegisterGlfwWindowBackend();
    auto window = sparrow::platform::WindowFactory::Create({{64, 32}, "vulkan-descriptor-draw-smoke", false});
    if (!window) { return 2; }
    RealVulkanInstanceApi instanceApi;
    RealVulkanDeviceApi deviceApi;
    RealVulkanCommandApi commandApi;
    RealVulkanBufferApi bufferApi;
    RealVulkanPipelineApi pipelineApi;
    BackendCreateDesc backendDesc;
    backendDesc.backend = GraphicsBackend::Vulkan;
#ifndef NDEBUG
    backendDesc.enableValidation = true;
#endif
    auto backend = VulkanBackend::Create(instanceApi, backendDesc);
    if (!backend || !backend.Value()->CreateSurface(window.Value()->NativeHandle())) { return 2; }
    auto selected = SelectDevice(
        deviceApi.EnumeratePhysicalDevices(backend.Value()->InstanceHandle(), backend.Value()->SurfaceHandle()));
    if (!selected) { return 2; }
    auto queues = PlanQueues(selected.Value().queueFamilies);
    if (!queues) { return 2; }
    auto device = VulkanDevice::Create(backend.Value()->InstanceHandle(), deviceApi, commandApi, bufferApi, pipelineApi, selected.Value(), queues.Value());
    if (!device) { return 2; }
    VkPhysicalDeviceProperties properties{};
    const auto adapter = deviceApi.PhysicalDeviceHandle(selected.Value().stableId);
    bufferApi.GetPhysicalDeviceProperties(adapter, &properties);
    const auto alignment = std::max<VkDeviceSize>(16, properties.limits.minUniformBufferOffsetAlignment);
    if (alignment > std::numeric_limits<std::uint32_t>::max()) { return 2; }
    if (auto result = Draw(*device.Value(), adapter, static_cast<std::uint32_t>(alignment), vertex, fragment, stagedUpload); !result) {
        std::fprintf(stderr, "%s: %s\n", result.ErrorValue().context.c_str(), result.ErrorValue().message.c_str());
        return 3;
    }
    device.Value().reset();
    return backend.Value()->DiagnosticsErrorCount() == 0 ? 0 : 4;
}
