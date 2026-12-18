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
#include <fstream>
#include <limits>
#include <vector>

namespace {

using namespace sparrow::rhi;
using namespace sparrow::vulkan;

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

void Transition(VkCommandBuffer command, VkImage image, VkImageLayout before, VkImageLayout after,
    VkAccessFlags read, VkAccessFlags write, VkPipelineStageFlags src, VkPipelineStageFlags dst) {
    VkImageMemoryBarrier barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.srcAccessMask = read;
    barrier.dstAccessMask = write;
    barrier.oldLayout = before;
    barrier.newLayout = after;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = image;
    barrier.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    vkCmdPipelineBarrier(command, src, dst, 0, 0, nullptr, 0, nullptr, 1, &barrier);
}

sparrow::Result<void> Draw(VulkanDevice& device, std::uint32_t dynamicOffset,
    const std::vector<std::byte>& vertCode, const std::vector<std::byte>& fragCode) {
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
    auto buffer = device.CreateBuffer({static_cast<std::uint64_t>(dynamicOffset) + sizeof(tint), BufferUsage::Constant});
    if (!buffer) { return buffer.ErrorValue(); }
    if (auto uploaded = buffer.Value()->Upload(dynamicOffset, reinterpret_cast<const std::byte*>(tint.data()), sizeof(tint)); !uploaded) {
        return uploaded.ErrorValue();
    }
    auto constants = device.CreateResourceView(*buffer.Value(), {ResourceViewType::ConstantBuffer, 0, sizeof(tint)});
    auto texture = device.CreateTexture({
        TextureDimension::Texture2D, TextureFormat::Rgba8Unorm, TextureUsage::Sampled | TextureUsage::CopyDst, {1, 1, 1}
    });
    auto target = device.CreateTexture({
        TextureDimension::Texture2D, TextureFormat::Rgba8Unorm, TextureUsage::ColorAttachment, {32, 16, 1}
    });
    if (!constants) { return constants.ErrorValue(); }
    if (!texture) { return texture.ErrorValue(); }
    if (!target) { return target.ErrorValue(); }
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
    auto queue = device.CreateVulkanGraphicsQueue();
    auto& command = *list.Value();
    if (auto result = command.Begin(); !result) { return result.ErrorValue(); }
    const auto native = static_cast<VulkanCommandList&>(command).Handle();
    const auto image = static_cast<const VulkanTexture&>(*texture.Value()).Handle();
    const auto color = static_cast<const VulkanTexture&>(*target.Value()).Handle();
    Transition(native, image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        0, VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
    const VkClearColorValue white{{1.0f, 1.0f, 1.0f, 1.0f}};
    const VkImageSubresourceRange range{VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    vkCmdClearColorImage(native, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &white, 1, &range);
    Transition(native, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
    Transition(native, color, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        0, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT);

    RenderingDesc rendering;
    rendering.extent = {32, 16};
    rendering.colors = {{colorView.Value().get()}};
    if (auto result = command.BeginRendering(rendering); !result) { return result.ErrorValue(); }
    if (auto result = command.BindPipeline(pipeline.Value().get()); !result) { return result.ErrorValue(); }
    if (auto result = command.BindResourceSet(0, *descriptors.Value(), {dynamicOffset}); !result) { return result.ErrorValue(); }
    if (auto result = command.Draw(3, 1, 0, 0); !result) { return result.ErrorValue(); }
    if (auto result = command.EndRendering(); !result) { return result.ErrorValue(); }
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
    return command.Reset();
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 3) { return 2; }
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
    bufferApi.GetPhysicalDeviceProperties(deviceApi.PhysicalDeviceHandle(selected.Value().stableId), &properties);
    const auto alignment = std::max<VkDeviceSize>(16, properties.limits.minUniformBufferOffsetAlignment);
    if (alignment > std::numeric_limits<std::uint32_t>::max()) { return 2; }
    if (auto result = Draw(*device.Value(), static_cast<std::uint32_t>(alignment), vertex, fragment); !result) {
        std::fprintf(stderr, "%s: %s\n", result.ErrorValue().context.c_str(), result.ErrorValue().message.c_str());
        return 3;
    }
    device.Value().reset();
    return backend.Value()->DiagnosticsErrorCount() == 0 ? 0 : 4;
}
