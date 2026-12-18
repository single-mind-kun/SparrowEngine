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
    Private/VulkanAllocator.cpp
    Private/VulkanBindingLayout.cpp
    Private/VulkanResourceBinding.cpp
    Private/VulkanResourceBarrier.cpp
    Private/VulkanTexture.cpp
    Private/VulkanUploadQueue.cpp
    Private/VulkanSampler.cpp
    Private/VulkanShaderModule.cpp
    Private/VulkanPipeline.cpp
)
add_library(sparrow::backend_vulkan ALIAS sparrow_backend_vulkan)

target_compile_features(sparrow_backend_vulkan PUBLIC cxx_std_17)

target_include_directories(sparrow_backend_vulkan
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Public>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/Private"
)

find_package(Vulkan REQUIRED)
target_include_directories(sparrow_backend_vulkan SYSTEM PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/External/VulkanMemoryAllocator")

target_link_libraries(sparrow_backend_vulkan
    PUBLIC
        sparrow::rhi
        sparrow::platform
        sparrow::foundation
    PRIVATE
        Vulkan::Vulkan
)

sparrow_enable_warnings(sparrow_backend_vulkan)

# Installed for structural completeness, but not exported: the Vulkan backend
# and its private Vulkan loader dependency stay out of the public SDK surface.
install(TARGETS sparrow_backend_vulkan
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(DIRECTORY Public/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(FILES External/VulkanMemoryAllocator/LICENSE.txt DESTINATION licenses/vma)
