#include "VulkanSwapchain.h"

#include "SwapchainSelector.h"
#include "VulkanSynchronization.h"

#include <string>
#include <utility>

namespace sparrow::vulkan {
namespace {

VkFormat ToVkFormat(sparrow::rhi::ColorFormat format) {
    switch (format) {
        case sparrow::rhi::ColorFormat::Bgra8Srgb:
            return VK_FORMAT_B8G8R8A8_SRGB;
        case sparrow::rhi::ColorFormat::Bgra8Unorm:
            return VK_FORMAT_B8G8R8A8_UNORM;
        case sparrow::rhi::ColorFormat::Rgba8Srgb:
            return VK_FORMAT_R8G8B8A8_SRGB;
        case sparrow::rhi::ColorFormat::Rgba8Unorm:
            return VK_FORMAT_R8G8B8A8_UNORM;
        default:
            return VK_FORMAT_UNDEFINED;
    }
}

VkPresentModeKHR ToVkPresentMode(sparrow::rhi::PresentMode mode) {
    switch (mode) {
        case sparrow::rhi::PresentMode::Immediate:
            return VK_PRESENT_MODE_IMMEDIATE_KHR;
        case sparrow::rhi::PresentMode::Mailbox:
            return VK_PRESENT_MODE_MAILBOX_KHR;
        case sparrow::rhi::PresentMode::Fifo:
            return VK_PRESENT_MODE_FIFO_KHR;
        case sparrow::rhi::PresentMode::FifoRelaxed:
            return VK_PRESENT_MODE_FIFO_RELAXED_KHR;
        default:
            return VK_PRESENT_MODE_FIFO_KHR;
    }
}

sparrow::rhi::AcquireResult MapAcquire(VkResult result, std::uint32_t index) {
    sparrow::rhi::AcquireResult acquired;
    switch (result) {
        case VK_SUCCESS:
            acquired.status = sparrow::rhi::AcquireStatus::Success;
            acquired.imageIndex = index;
            break;
        case VK_SUBOPTIMAL_KHR:
            acquired.status = sparrow::rhi::AcquireStatus::Suboptimal;
            acquired.imageIndex = index;
            break;
        case VK_ERROR_OUT_OF_DATE_KHR:
            acquired.status = sparrow::rhi::AcquireStatus::OutOfDate;
            break;
        default:
            acquired.status = sparrow::rhi::AcquireStatus::Error;
            break;
    }
    return acquired;
}

sparrow::rhi::PresentStatus MapPresent(VkResult result) {
    switch (result) {
        case VK_SUCCESS:
            return sparrow::rhi::PresentStatus::Success;
        case VK_SUBOPTIMAL_KHR:
            return sparrow::rhi::PresentStatus::Suboptimal;
        case VK_ERROR_OUT_OF_DATE_KHR:
            return sparrow::rhi::PresentStatus::OutOfDate;
        default:
            return sparrow::rhi::PresentStatus::Error;
    }
}

}  // namespace

sparrow::Result<std::unique_ptr<VulkanSwapchain>> VulkanSwapchain::Create(
    IVulkanSwapchainApi& api,
    VkDevice device,
    VkSurfaceKHR surface,
    std::uint32_t graphicsFamily,
    std::uint32_t presentFamily,
    const sparrow::rhi::SwapchainDesc& desc) {
    const SharingConfig sharing = SelectSharing(graphicsFamily, presentFamily);

    VkSwapchainCreateInfoKHR info{};
    info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    info.surface = surface;
    info.minImageCount = desc.imageCount;
    info.imageFormat = ToVkFormat(desc.format);
    info.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
    info.imageExtent = VkExtent2D{desc.extent.width, desc.extent.height};
    info.imageArrayLayers = 1;
    info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    info.imageSharingMode = sharing.mode;
    info.queueFamilyIndexCount = static_cast<std::uint32_t>(sharing.indices.size());
    info.pQueueFamilyIndices = sharing.indices.empty() ? nullptr : sharing.indices.data();
    info.preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
    info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    info.presentMode = ToVkPresentMode(desc.presentMode);
    info.clipped = VK_TRUE;
    info.oldSwapchain = VK_NULL_HANDLE;

    VkSwapchainKHR swapchain = VK_NULL_HANDLE;
    const VkResult createResult = api.CreateSwapchainKHR(device, &info, &swapchain);
    if (createResult != VK_SUCCESS) {
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "vkCreateSwapchainKHR failed: " + std::to_string(createResult)}
            .WithContext("vkCreateSwapchainKHR");
    }

    auto owner = std::unique_ptr<VulkanSwapchain>(new VulkanSwapchain(api, device, swapchain, desc));

    std::uint32_t imageCount = 0;
    api.GetSwapchainImagesKHR(device, swapchain, &imageCount, nullptr);
    std::vector<VkImage> images(imageCount);
    api.GetSwapchainImagesKHR(device, swapchain, &imageCount, images.data());
    owner->images_ = images;

    const VkFormat format = ToVkFormat(desc.format);
    for (std::uint32_t i = 0; i < imageCount; ++i) {
        VkImageViewCreateInfo viewInfo{};
        viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        viewInfo.image = images[i];
        viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        viewInfo.format = format;
        viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        viewInfo.subresourceRange.levelCount = 1;
        viewInfo.subresourceRange.layerCount = 1;

        VkImageView view = VK_NULL_HANDLE;
        const VkResult viewResult = api.CreateImageView(device, &viewInfo, &view);
        if (viewResult != VK_SUCCESS) {
            return sparrow::Error{sparrow::ErrorCode::BackendFailure, "vkCreateImageView failed: " + std::to_string(viewResult)}
                .WithContext("vkCreateImageView");
        }
        owner->views_.push_back(view);
    }

    return owner;
}

VulkanSwapchain::VulkanSwapchain(IVulkanSwapchainApi& api, VkDevice device, VkSwapchainKHR swapchain, sparrow::rhi::SwapchainDesc desc)
    : api_(api), device_(device), swapchain_(swapchain), desc_(desc) {}

VulkanSwapchain::~VulkanSwapchain() {
    for (const auto view : views_) {
        api_.DestroyImageView(device_, view);
    }
    views_.clear();
    if (swapchain_ != VK_NULL_HANDLE) {
        api_.DestroySwapchainKHR(device_, swapchain_);
        swapchain_ = VK_NULL_HANDLE;
    }
}

VkImageView VulkanSwapchain::ImageView(std::uint32_t index) const {
    if (index >= views_.size()) {
        return VK_NULL_HANDLE;
    }
    return views_[index];
}

VkImage VulkanSwapchain::Image(std::uint32_t index) const {
    if (index >= images_.size()) {
        return VK_NULL_HANDLE;
    }
    return images_[index];
}

void* VulkanSwapchain::ColorView(std::uint32_t index) const {
    return static_cast<void*>(ImageView(index));
}

void* VulkanSwapchain::ColorImage(std::uint32_t index) const {
    return static_cast<void*>(Image(index));
}

sparrow::rhi::AcquireResult VulkanSwapchain::Acquire(IVulkanSwapchainApi& api, VkSemaphore semaphore) {
    std::uint32_t index = 0;
    const VkResult result = api.AcquireNextImageKHR(device_, swapchain_, UINT64_MAX, semaphore, VK_NULL_HANDLE, &index);
    return MapAcquire(result, index);
}

sparrow::rhi::AcquireResult VulkanSwapchain::Acquire(const sparrow::rhi::ISemaphore* signalSemaphore) {
    VkSemaphore vkSemaphore = VK_NULL_HANDLE;
    if (signalSemaphore != nullptr) {
        vkSemaphore = static_cast<const VulkanSemaphore*>(signalSemaphore)->Handle();
    }
    return Acquire(api_, vkSemaphore);
}

}  // namespace sparrow::vulkan
