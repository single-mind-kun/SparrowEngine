#include "DeviceSelector.h"
#include "QueuePlanner.h"
#include "SwapchainSelector.h"
#include "VulkanBackend.h"
#include "VulkanBufferApi.h"
#include "VulkanCommandApi.h"
#include "VulkanCommandList.h"
#include "VulkanDevice.h"
#include "VulkanDeviceApi.h"
#include "VulkanInstanceApi.h"
#include "VulkanPipelineApi.h"
#include "VulkanQueue.h"
#include "VulkanSwapchain.h"
#include "VulkanSwapchainApi.h"
#include "VulkanSynchronization.h"

#include <Sparrow/Foundation/Log.h>
#include <Sparrow/Platform/WindowBackend.h>
#include <Sparrow/Platform/WindowFactory.h>

#include <vulkan/vulkan.h>

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <vector>

namespace {

std::vector<std::byte> ReadFile(const char* path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        return {};
    }
    file.seekg(0, std::ios::end);
    const auto size = file.tellg();
    file.seekg(0, std::ios::beg);
    std::vector<std::byte> data(static_cast<std::size_t>(size));
    file.read(reinterpret_cast<char*>(data.data()), size);
    return data;
}

}  // namespace

int main() {
    sparrow::SetLogSink([](const sparrow::LogRecord& record) { std::fprintf(stderr, "%s\n", record.message.c_str()); });
    sparrow::SetMinimumLogLevel(sparrow::LogLevel::Warning);

    auto vertCode = ReadFile("assets/shaders/MvpTriangle.vert.spv");
    auto fragCode = ReadFile("assets/shaders/MvpTriangle.frag.spv");
    if (vertCode.empty() || fragCode.empty()) {
        return 2;
    }

    sparrow::platform::RegisterGlfwWindowBackend();
    auto window = sparrow::platform::WindowFactory::Create({{640, 480}, "vulkan-pipeline-smoke", false});
    if (!window) {
        return 2;
    }

    sparrow::vulkan::RealVulkanInstanceApi instanceApi;
    sparrow::rhi::BackendCreateDesc backendDesc;
    backendDesc.backend = sparrow::rhi::GraphicsBackend::Vulkan;
#ifdef NDEBUG
    backendDesc.enableValidation = false;
#else
    backendDesc.enableValidation = true;
#endif
    auto backend = sparrow::vulkan::VulkanBackend::Create(instanceApi, backendDesc);
    if (!backend) {
        return 2;
    }
    if (!backend.Value()->CreateSurface(window.Value()->NativeHandle())) {
        return 2;
    }

    sparrow::vulkan::RealVulkanDeviceApi deviceApi;
    auto candidates = deviceApi.EnumeratePhysicalDevices(backend.Value()->InstanceHandle(), backend.Value()->SurfaceHandle());
    auto selected = sparrow::vulkan::SelectDevice(candidates);
    if (!selected) {
        return 2;
    }
    auto plan = sparrow::vulkan::PlanQueues(selected.Value().queueFamilies);
    if (!plan) {
        return 2;
    }

    sparrow::vulkan::RealVulkanCommandApi commandApi;
    sparrow::vulkan::RealVulkanBufferApi bufferApi;
    sparrow::vulkan::RealVulkanPipelineApi pipelineApi;
    auto device = sparrow::vulkan::VulkanDevice::Create(backend.Value()->InstanceHandle(), deviceApi, commandApi, bufferApi, pipelineApi, selected.Value(), plan.Value());
    if (!device) {
        return 2;
    }

    auto vertex = device.Value()->CreateShaderModule({sparrow::rhi::ShaderStage::Vertex, vertCode.data(), static_cast<std::uint64_t>(vertCode.size())}).Value();
    auto fragment = device.Value()->CreateShaderModule({sparrow::rhi::ShaderStage::Fragment, fragCode.data(), static_cast<std::uint64_t>(fragCode.size())}).Value();

    sparrow::rhi::GraphicsPipelineDesc pipelineDesc;
    pipelineDesc.vertex = vertex.get();
    pipelineDesc.fragment = fragment.get();
    pipelineDesc.bindings = {{0, 20}};
    pipelineDesc.attributes = {{0, 0, sparrow::rhi::VertexFormat::Float2, 0}, {1, 0, sparrow::rhi::VertexFormat::Float3, 8}};
    pipelineDesc.colorFormat = sparrow::rhi::ColorFormat::Bgra8Srgb;
    auto pipeline = device.Value()->CreateGraphicsPipeline(pipelineDesc);
    if (!pipeline) {
        return 2;
    }

    // Swapchain for the color attachment view.
    sparrow::vulkan::RealVulkanSwapchainApi swapchainApi;
    sparrow::rhi::SwapchainDesc swapchainDesc;
    swapchainDesc.format = sparrow::rhi::ColorFormat::Bgra8Srgb;
    swapchainDesc.presentMode = sparrow::rhi::PresentMode::Fifo;
    swapchainDesc.extent = {640, 480};
    swapchainDesc.imageCount = 2;
    auto swapchain = sparrow::vulkan::VulkanSwapchain::Create(swapchainApi, device.Value()->Handle(), backend.Value()->SurfaceHandle(), plan.Value().graphicsFamily, plan.Value().presentFamily, swapchainDesc);
    if (!swapchain) {
        return 2;
    }

    // Vertex buffer.
    sparrow::rhi::BufferDesc bufferDesc;
    bufferDesc.size = 60;
    bufferDesc.usage = sparrow::rhi::BufferUsage::Vertex;
    bufferDesc.access = sparrow::rhi::MemoryAccess::CpuToGpu;
    auto vertexBuffer = device.Value()->CreateBuffer(bufferDesc);
    if (!vertexBuffer) {
        return 2;
    }
    std::byte vertexData[60]{};
    if (!vertexBuffer.Value()->Upload(0, vertexData, 60)) {
        return 2;
    }

    auto acquireSemaphore = device.Value()->CreateBinarySemaphore();
    if (!acquireSemaphore) {
        return 2;
    }
    auto acquire = swapchain.Value()->Acquire(swapchainApi, static_cast<sparrow::vulkan::VulkanSemaphore*>(acquireSemaphore.Value().get())->Handle());
    if (acquire.status != sparrow::rhi::AcquireStatus::Success && acquire.status != sparrow::rhi::AcquireStatus::Suboptimal) {
        return 2;
    }
    const std::uint32_t imageIndex = *acquire.imageIndex;

    auto commandList = device.Value()->CreateCommandList().Value();
    commandList->Begin();

    // Transition the color attachment image to COLOR_ATTACHMENT_OPTIMAL.
    VkImageMemoryBarrier barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.srcAccessMask = 0;
    barrier.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    barrier.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = swapchain.Value()->Image(imageIndex);
    barrier.subresourceRange = VkImageSubresourceRange{VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    vkCmdPipelineBarrier(static_cast<sparrow::vulkan::VulkanCommandList*>(commandList.get())->Handle(),
                         VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, 0,
                         0, nullptr, 0, nullptr, 1, &barrier);

    sparrow::rhi::RenderingTarget target;
    target.extent = {640, 480};
    target.colorView = swapchain.Value()->ImageView(imageIndex);
    commandList->BeginRendering(target);
    commandList->BindPipeline(pipeline.Value().get());
    commandList->BindVertexBuffer(0, vertexBuffer.Value().get(), 0);
    commandList->Draw(3, 1, 0, 0);
    commandList->EndRendering();
    commandList->End();

    auto queue = device.Value()->CreateVulkanGraphicsQueue();
    auto fence = device.Value()->CreateFence().Value();
    sparrow::rhi::QueueSubmitDesc submitDesc;
    submitDesc.commandLists = {commandList.get()};
    submitDesc.waitSemaphores = {acquireSemaphore.Value().get()};
    submitDesc.completionFence = fence.get();
    if (!queue->Submit(submitDesc)) {
        return 2;
    }
    if (fence->Wait(5000000000ULL) != sparrow::rhi::FenceWaitStatus::Success) {
        return 3;
    }
    queue->WaitIdle();

    if (backend.Value()->Diagnostics().ErrorCount() != 0) {
        return 5;
    }
    return 0;
}
