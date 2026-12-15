add_library(sparrow_backend_vulkan STATIC
    Private/VulkanInstance.cpp
    Private/VulkanDiagnostics.cpp
    Private/VulkanSurface.cpp
    Private/VulkanBackend.cpp
    Private/RegisterVulkanBackend.cpp
    Private/DeviceSelector.cpp
    Private/QueuePlanner.cpp
    Private/VulkanDevice.cpp
    Private/VulkanQueue.cpp
    Private/SwapchainSelector.cpp
    Private/VulkanSwapchain.cpp
    Private/VulkanCommandList.cpp
    Private/VulkanSynchronization.cpp
    Private/VulkanBuffer.cpp
    Private/VulkanShaderModule.cpp
    Private/VulkanPipeline.cpp
)
add_library(sparrow::backend_vulkan ALIAS sparrow_backend_vulkan)

target_compile_features(sparrow_backend_vulkan PUBLIC cxx_std_17)

target_include_directories(sparrow_backend_vulkan
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Public>"
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/Private"
)

find_package(Vulkan REQUIRED)

target_link_libraries(sparrow_backend_vulkan
    PUBLIC
        sparrow::rhi
        sparrow::platform
        sparrow::foundation
    PRIVATE
        Vulkan::Vulkan
)

sparrow_enable_warnings(sparrow_backend_vulkan)
