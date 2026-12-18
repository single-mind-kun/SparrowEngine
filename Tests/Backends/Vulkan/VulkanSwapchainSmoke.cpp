#include "DeviceSelector.h"
#include "QueuePlanner.h"
#include "SwapchainSelector.h"
#include "VulkanBackend.h"
#include "VulkanDevice.h"
#include "VulkanDeviceApi.h"
#include "VulkanInstanceApi.h"
#include "VulkanSwapchain.h"
#include "VulkanSwapchainApi.h"

#include <Sparrow/Platform/WindowBackend.h>
#include <Sparrow/Platform/WindowFactory.h>

#include <Sparrow/Foundation/Log.h>

#include <vulkan/vulkan.h>

#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {

sparrow::vulkan::SurfaceCapabilities QuerySurfaceCaps(VkPhysicalDevice physicalDevice, VkSurfaceKHR surface) {
    VkSurfaceCapabilitiesKHR caps{};
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, surface, &caps);
    sparrow::vulkan::SurfaceCapabilities out;
    out.minImageCount = caps.minImageCount;
    out.maxImageCount = caps.maxImageCount;
    out.currentExtent = {caps.currentExtent.width, caps.currentExtent.height};
    out.minImageExtent = {caps.minImageExtent.width, caps.minImageExtent.height};
    out.maxImageExtent = {caps.maxImageExtent.width, caps.maxImageExtent.height};
    return out;
}

std::vector<sparrow::rhi::ColorFormat> QuerySurfaceFormats(VkPhysicalDevice physicalDevice, VkSurfaceKHR surface) {
    std::uint32_t count = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &count, nullptr);
    std::vector<VkSurfaceFormatKHR> formats(count);
    vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &count, formats.data());
    std::vector<sparrow::rhi::ColorFormat> result;
    for (const auto& format : formats) {
        switch (format.format) {
            case VK_FORMAT_B8G8R8A8_SRGB:
                result.push_back(sparrow::rhi::ColorFormat::Bgra8Srgb);
                break;
            case VK_FORMAT_B8G8R8A8_UNORM:
                result.push_back(sparrow::rhi::ColorFormat::Bgra8Unorm);
                break;
            case VK_FORMAT_R8G8B8A8_SRGB:
                result.push_back(sparrow::rhi::ColorFormat::Rgba8Srgb);
                break;
            case VK_FORMAT_R8G8B8A8_UNORM:
                result.push_back(sparrow::rhi::ColorFormat::Rgba8Unorm);
                break;
            default:
                break;
        }
    }
    return result;
}

std::vector<sparrow::rhi::PresentMode> QueryPresentModes(VkPhysicalDevice physicalDevice, VkSurfaceKHR surface) {
    std::uint32_t count = 0;
    vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &count, nullptr);
    std::vector<VkPresentModeKHR> modes(count);
    vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &count, modes.data());
    std::vector<sparrow::rhi::PresentMode> result;
    for (const auto mode : modes) {
        switch (mode) {
            case VK_PRESENT_MODE_MAILBOX_KHR:
                result.push_back(sparrow::rhi::PresentMode::Mailbox);
                break;
            case VK_PRESENT_MODE_FIFO_KHR:
                result.push_back(sparrow::rhi::PresentMode::Fifo);
                break;
            case VK_PRESENT_MODE_IMMEDIATE_KHR:
                result.push_back(sparrow::rhi::PresentMode::Immediate);
                break;
            case VK_PRESENT_MODE_FIFO_RELAXED_KHR:
                result.push_back(sparrow::rhi::PresentMode::FifoRelaxed);
                break;
            default:
                break;
        }
    }
    return result;
}

}  // namespace

int main() {
    sparrow::SetLogSink([](const sparrow::LogRecord& record) {
        std::fprintf(stderr, "[%s] %s\n", record.message.c_str(), "");
    });
    sparrow::SetMinimumLogLevel(sparrow::LogLevel::Warning);

    sparrow::platform::RegisterGlfwWindowBackend();
    auto window = sparrow::platform::WindowFactory::Create({{640, 480}, "vulkan-swapchain-smoke", false});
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
    sparrow::vulkan::RealVulkanCommandApi commandApi;
    sparrow::vulkan::RealVulkanBufferApi bufferApi;
    sparrow::vulkan::RealVulkanPipelineApi pipelineApi;
    auto candidates = deviceApi.EnumeratePhysicalDevices(backend.Value()->InstanceHandle(), backend.Value()->SurfaceHandle());
    auto selected = sparrow::vulkan::SelectDevice(candidates);
    if (!selected) {
        return 2;
    }
    auto plan = sparrow::vulkan::PlanQueues(selected.Value().queueFamilies);
    if (!plan) {
        return 2;
    }

    VkPhysicalDevice physicalDevice = deviceApi.PhysicalDeviceHandle(selected.Value().stableId);
    const auto extent = window.Value()->FramebufferExtent();
    auto swapchainDesc = sparrow::vulkan::SelectSwapchain(
        QuerySurfaceCaps(physicalDevice, backend.Value()->SurfaceHandle()),
        QuerySurfaceFormats(physicalDevice, backend.Value()->SurfaceHandle()),
        QueryPresentModes(physicalDevice, backend.Value()->SurfaceHandle()),
        sparrow::rhi::Extent2D{extent.width, extent.height});

    auto device = sparrow::vulkan::VulkanDevice::Create(backend.Value()->InstanceHandle(), deviceApi, commandApi, bufferApi, pipelineApi, selected.Value(), plan.Value());
    if (!device) {
        return 2;
    }

    sparrow::vulkan::RealVulkanSwapchainApi swapchainApi;
    auto swapchain = sparrow::vulkan::VulkanSwapchain::Create(
        swapchainApi, device.Value()->Handle(), backend.Value()->SurfaceHandle(), plan.Value().graphicsFamily, plan.Value().presentFamily, swapchainDesc, device.Value()->SwapchainImages());
    if (!swapchain) {
        return 2;
    }

    VkSemaphore semaphore = VK_NULL_HANDLE;
    VkSemaphoreCreateInfo semaphoreInfo{};
    semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    swapchainApi.CreateSemaphore(device.Value()->Handle(), &semaphoreInfo, &semaphore);

    auto acquire = swapchain.Value()->Acquire(swapchainApi, semaphore);
    if (acquire.status == sparrow::rhi::AcquireStatus::Error) {
        return 2;
    }

    // 等待队列空闲，释放 acquire 使用的 semaphore（present 及布局转换延后到 P1.C09）。
    auto graphicsQueue = device.Value()->CreateVulkanGraphicsQueue();
    graphicsQueue->WaitIdle();

    if (semaphore != VK_NULL_HANDLE) {
        swapchainApi.DestroySemaphore(device.Value()->Handle(), semaphore);
    }

    if (backend.Value()->Diagnostics().ErrorCount() != 0) {
        return 5;
    }

    return 0;
}
