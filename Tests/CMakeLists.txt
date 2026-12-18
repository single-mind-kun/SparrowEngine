add_executable(sparrow_build_system_smoke
    BuildSystemSmoke.cpp
)

target_compile_features(sparrow_build_system_smoke PRIVATE cxx_std_17)
target_link_libraries(sparrow_build_system_smoke
    PRIVATE
        sparrow::core
        sparrow::platform
)
sparrow_enable_warnings(sparrow_build_system_smoke)

add_test(
    NAME sparrow.build-system-smoke
    COMMAND sparrow_build_system_smoke
)
set_tests_properties(sparrow.build-system-smoke PROPERTIES LABELS "unit;smoke")

add_test(
    NAME sparrow.no-global-build-commands
    COMMAND
        ${CMAKE_COMMAND}
        -DSPARROW_SOURCE_DIR=${PROJECT_SOURCE_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CMake/CheckNoGlobalBuildCommands.cmake
)
set_tests_properties(sparrow.no-global-build-commands PROPERTIES LABELS "architecture;smoke")

add_executable(sparrow_foundation_headers
    Foundation/FoundationHeaderTests.cpp
)

target_compile_features(sparrow_foundation_headers PRIVATE cxx_std_17)
target_link_libraries(sparrow_foundation_headers
    PRIVATE
        sparrow::foundation
)
sparrow_enable_warnings(sparrow_foundation_headers)

add_test(
    NAME foundation.headers
    COMMAND sparrow_foundation_headers
)
set_tests_properties(foundation.headers PROPERTIES LABELS "unit;smoke")

add_executable(sparrow_foundation_tests
    Foundation/ResultTests.cpp
    TestSupport/TestMain.cpp
)

target_compile_features(sparrow_foundation_tests PRIVATE cxx_std_17)
target_link_libraries(sparrow_foundation_tests
    PRIVATE
        sparrow::foundation
)
sparrow_enable_warnings(sparrow_foundation_tests)

add_test(
    NAME foundation.result
    COMMAND sparrow_foundation_tests
)
set_tests_properties(foundation.result PROPERTIES LABELS "unit;smoke")

add_executable(sparrow_foundation_log_tests
    Foundation/LogTests.cpp
    TestSupport/TestMain.cpp
)

target_compile_features(sparrow_foundation_log_tests PRIVATE cxx_std_17)
target_link_libraries(sparrow_foundation_log_tests
    PRIVATE
        sparrow::foundation
)
sparrow_enable_warnings(sparrow_foundation_log_tests)

add_test(
    NAME foundation.log
    COMMAND sparrow_foundation_log_tests
)
set_tests_properties(foundation.log PROPERTIES LABELS "unit")

# Assertion policy: the death probe only makes sense in Debug, where SP_ASSERT
# aborts (nonzero exit). CTest is told to expect failure (WILL_FAIL TRUE), so a
# crashing probe counts as a pass. The release probe only runs in Release, where
# SP_ASSERT is unevaluated and sideEffects must stay 0. Each test is registered
# only for the single configuration it validates via the CONFIGURATIONS keyword,
# so neither is run (and neither can spuriously fail) under the other config.

add_executable(sparrow_assert_death_probe
    Foundation/AssertDeathProbe.cpp
)
target_compile_features(sparrow_assert_death_probe PRIVATE cxx_std_17)
target_link_libraries(sparrow_assert_death_probe
    PRIVATE
        sparrow::foundation
)
sparrow_enable_warnings(sparrow_assert_death_probe)

add_test(
    NAME foundation.assert.death
    COMMAND sparrow_assert_death_probe
    CONFIGURATIONS Debug
)
set_tests_properties(foundation.assert.death PROPERTIES
    WILL_FAIL TRUE
    LABELS "assert"
    TIMEOUT 15
)

add_executable(sparrow_assert_release_tests
    Foundation/AssertReleaseTests.cpp
)
target_compile_features(sparrow_assert_release_tests PRIVATE cxx_std_17)
target_link_libraries(sparrow_assert_release_tests
    PRIVATE
        sparrow::foundation
)
sparrow_enable_warnings(sparrow_assert_release_tests)

add_test(
    NAME foundation.assert.release
    COMMAND sparrow_assert_release_tests
    CONFIGURATIONS Release
)
set_tests_properties(foundation.assert.release PROPERTIES LABELS "assert")

# --- Platform window contract (P1.C03): CPU-only, no GLFW/Vulkan link ---

add_executable(sparrow_platform_window_types
    Platform/WindowTypesTests.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_platform_window_types PRIVATE cxx_std_17)
target_include_directories(sparrow_platform_window_types PRIVATE
    "${CMAKE_SOURCE_DIR}/Platform/Public"
)
target_link_libraries(sparrow_platform_window_types PRIVATE sparrow::foundation)
sparrow_enable_warnings(sparrow_platform_window_types)
add_test(NAME platform.window-types COMMAND sparrow_platform_window_types)
set_tests_properties(platform.window-types PROPERTIES LABELS "unit")

add_executable(sparrow_platform_native_handle
    Platform/NativeWindowHandleTests.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_platform_native_handle PRIVATE cxx_std_17)
target_include_directories(sparrow_platform_native_handle PRIVATE
    "${CMAKE_SOURCE_DIR}/Platform/Public"
)
target_link_libraries(sparrow_platform_native_handle PRIVATE sparrow::foundation)
sparrow_enable_warnings(sparrow_platform_native_handle)
add_test(NAME platform.native-handle COMMAND sparrow_platform_native_handle)
set_tests_properties(platform.native-handle PROPERTIES LABELS "unit")

add_executable(sparrow_platform_window_contract
    Platform/WindowContractTests.cpp
    Fakes/Platform/FakeWindow.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_platform_window_contract PRIVATE cxx_std_17)
target_include_directories(sparrow_platform_window_contract PRIVATE
    "${CMAKE_SOURCE_DIR}/Platform/Public"
)
target_link_libraries(sparrow_platform_window_contract PRIVATE sparrow::foundation)
sparrow_enable_warnings(sparrow_platform_window_contract)
add_test(NAME platform.window-contract COMMAND sparrow_platform_window_contract)
set_tests_properties(platform.window-contract PROPERTIES LABELS "unit")

add_executable(sparrow_platform_public_headers
    Architecture/PlatformPublicHeaders.cpp
)
target_compile_features(sparrow_platform_public_headers PRIVATE cxx_std_17)
target_include_directories(sparrow_platform_public_headers PRIVATE
    "${CMAKE_SOURCE_DIR}/Platform/Public"
)
target_link_libraries(sparrow_platform_public_headers PRIVATE sparrow::foundation)
sparrow_enable_warnings(sparrow_platform_public_headers)
add_test(NAME platform.headers COMMAND sparrow_platform_public_headers)
set_tests_properties(platform.headers PROPERTIES LABELS "unit")

add_executable(sparrow_platform_contract_consumer
    Architecture/PlatformContractConsumer.cpp
)
target_compile_features(sparrow_platform_contract_consumer PRIVATE cxx_std_17)
target_include_directories(sparrow_platform_contract_consumer PRIVATE
    "${CMAKE_SOURCE_DIR}/Platform/Public"
)
target_link_libraries(sparrow_platform_contract_consumer PRIVATE sparrow::foundation)
sparrow_enable_warnings(sparrow_platform_contract_consumer)
add_test(NAME platform.contract-consumer COMMAND sparrow_platform_contract_consumer)
set_tests_properties(platform.contract-consumer PROPERTIES LABELS "unit")

# --- GLFW window backend (P1.C04): Fake-based CPU unit tests + real smoke ---

add_executable(sparrow_platform_glfw_runtime
    Platform/GlfwRuntimeTests.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_platform_glfw_runtime PRIVATE cxx_std_17)
target_include_directories(sparrow_platform_glfw_runtime PRIVATE
    "${CMAKE_SOURCE_DIR}/Platform/Private"
    "${CMAKE_SOURCE_DIR}/Platform/External/glfw/include"
)
target_link_libraries(sparrow_platform_glfw_runtime PRIVATE sparrow::platform)
sparrow_enable_warnings(sparrow_platform_glfw_runtime)
add_test(NAME platform.glfw-runtime COMMAND sparrow_platform_glfw_runtime)
set_tests_properties(platform.glfw-runtime PROPERTIES LABELS "unit")

add_executable(sparrow_platform_glfw_window
    Platform/GlfwWindowTests.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_platform_glfw_window PRIVATE cxx_std_17)
target_include_directories(sparrow_platform_glfw_window PRIVATE
    "${CMAKE_SOURCE_DIR}/Platform/Private"
    "${CMAKE_SOURCE_DIR}/Platform/External/glfw/include"
)
target_link_libraries(sparrow_platform_glfw_window PRIVATE sparrow::platform)
sparrow_enable_warnings(sparrow_platform_glfw_window)
add_test(NAME platform.glfw-window COMMAND sparrow_platform_glfw_window)
set_tests_properties(platform.glfw-window PROPERTIES LABELS "unit")

add_executable(sparrow_platform_glfw_smoke
    Platform/GlfwWindowSmoke.cpp
)
target_compile_features(sparrow_platform_glfw_smoke PRIVATE cxx_std_17)
target_link_libraries(sparrow_platform_glfw_smoke PRIVATE sparrow::platform)
sparrow_enable_warnings(sparrow_platform_glfw_smoke)
add_test(NAME platform.glfw-smoke COMMAND sparrow_platform_glfw_smoke)
set_tests_properties(platform.glfw-smoke PROPERTIES LABELS "integration;smoke")

# --- RHI core contracts (P1.C05): CPU-only, backend-neutral ---

add_executable(sparrow_rhi_public_headers
    RHI/PublicHeadersTests.cpp
)
target_compile_features(sparrow_rhi_public_headers PRIVATE cxx_std_17)
target_link_libraries(sparrow_rhi_public_headers PRIVATE sparrow::rhi)
sparrow_enable_warnings(sparrow_rhi_public_headers)
add_test(NAME rhi.public-headers COMMAND sparrow_rhi_public_headers)
set_tests_properties(rhi.public-headers PROPERTIES LABELS "unit")

add_executable(sparrow_rhi_handle
    RHI/HandleTests.cpp
    Fakes/RHI/FakeDevice.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_rhi_handle PRIVATE cxx_std_17)
target_link_libraries(sparrow_rhi_handle PRIVATE sparrow::rhi)
sparrow_enable_warnings(sparrow_rhi_handle)
add_test(NAME rhi.handle COMMAND sparrow_rhi_handle)
set_tests_properties(rhi.handle PROPERTIES LABELS "unit")

add_executable(sparrow_rhi_backend_registry
    RHI/BackendRegistryTests.cpp
    Fakes/RHI/FakeBackend.cpp
    Fakes/RHI/FakeDevice.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_rhi_backend_registry PRIVATE cxx_std_17)
target_link_libraries(sparrow_rhi_backend_registry PRIVATE sparrow::rhi)
sparrow_enable_warnings(sparrow_rhi_backend_registry)
add_test(NAME rhi.backend-registry COMMAND sparrow_rhi_backend_registry)
set_tests_properties(rhi.backend-registry PROPERTIES LABELS "unit")

add_executable(sparrow_rhi_capabilities
    RHI/CapabilitiesTests.cpp
    Fakes/RHI/FakeBackend.cpp
    Fakes/RHI/FakeDevice.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_rhi_capabilities PRIVATE cxx_std_17)
target_link_libraries(sparrow_rhi_capabilities PRIVATE sparrow::rhi)
sparrow_enable_warnings(sparrow_rhi_capabilities)
add_test(NAME rhi.capabilities COMMAND sparrow_rhi_capabilities)
set_tests_properties(rhi.capabilities PROPERTIES LABELS "unit")

add_executable(sparrow_rhi_fake_backend
    RHI/FakeBackendTests.cpp
    Fakes/RHI/FakeBackend.cpp
    Fakes/RHI/FakeDevice.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_rhi_fake_backend PRIVATE cxx_std_17)
target_link_libraries(sparrow_rhi_fake_backend PRIVATE sparrow::rhi)
sparrow_enable_warnings(sparrow_rhi_fake_backend)
add_test(NAME rhi.fake-backend COMMAND sparrow_rhi_fake_backend)
set_tests_properties(rhi.fake-backend PROPERTIES LABELS "unit")

add_test(
    NAME rhi.public-boundary
    COMMAND
        ${CMAKE_COMMAND}
        -DSPARROW_SOURCE_DIR=${PROJECT_SOURCE_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CMake/CheckRhiPublicBoundary.cmake
)
set_tests_properties(rhi.public-boundary PROPERTIES LABELS "architecture")

# --- Vulkan backend (P1.C06): Fake-based unit tests + real-loader smokes ---

find_package(Vulkan REQUIRED)

set(vulkan_backend_private_include "${CMAKE_SOURCE_DIR}/Core/Backends/Vulkan/Private")

add_executable(sparrow_vulkan_instance_selection
    Backends/Vulkan/InstanceSelectionTests.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_vulkan_instance_selection PRIVATE cxx_std_17)
target_include_directories(sparrow_vulkan_instance_selection PRIVATE "${vulkan_backend_private_include}")
target_link_libraries(sparrow_vulkan_instance_selection PRIVATE sparrow::backend_vulkan Vulkan::Vulkan)
sparrow_enable_warnings(sparrow_vulkan_instance_selection)
add_test(NAME vulkan.instance-selection COMMAND sparrow_vulkan_instance_selection)
set_tests_properties(vulkan.instance-selection PROPERTIES LABELS "unit")

add_executable(sparrow_vulkan_diagnostics
    Backends/Vulkan/DiagnosticsTests.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_vulkan_diagnostics PRIVATE cxx_std_17)
target_include_directories(sparrow_vulkan_diagnostics PRIVATE "${vulkan_backend_private_include}")
target_link_libraries(sparrow_vulkan_diagnostics PRIVATE sparrow::backend_vulkan Vulkan::Vulkan)
sparrow_enable_warnings(sparrow_vulkan_diagnostics)
add_test(NAME vulkan.diagnostics COMMAND sparrow_vulkan_diagnostics)
set_tests_properties(vulkan.diagnostics PROPERTIES LABELS "unit")

add_executable(sparrow_vulkan_surface_lifecycle
    Backends/Vulkan/SurfaceLifecycleTests.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_vulkan_surface_lifecycle PRIVATE cxx_std_17)
target_include_directories(sparrow_vulkan_surface_lifecycle PRIVATE "${vulkan_backend_private_include}")
target_link_libraries(sparrow_vulkan_surface_lifecycle PRIVATE sparrow::backend_vulkan Vulkan::Vulkan)
sparrow_enable_warnings(sparrow_vulkan_surface_lifecycle)
add_test(NAME vulkan.surface-lifecycle COMMAND sparrow_vulkan_surface_lifecycle)
set_tests_properties(vulkan.surface-lifecycle PROPERTIES LABELS "unit")

add_executable(sparrow_vulkan_instance_smoke
    Backends/Vulkan/VulkanInstanceSmoke.cpp
)
target_compile_features(sparrow_vulkan_instance_smoke PRIVATE cxx_std_17)
target_include_directories(sparrow_vulkan_instance_smoke PRIVATE "${vulkan_backend_private_include}")
target_link_libraries(sparrow_vulkan_instance_smoke PRIVATE sparrow::backend_vulkan Vulkan::Vulkan)
sparrow_enable_warnings(sparrow_vulkan_instance_smoke)
add_test(NAME vulkan.instance-smoke COMMAND sparrow_vulkan_instance_smoke)
set_tests_properties(vulkan.instance-smoke PROPERTIES LABELS "integration;gpu" TIMEOUT 30)

add_executable(sparrow_vulkan_surface_smoke
    Backends/Vulkan/VulkanSurfaceSmoke.cpp
)
target_compile_features(sparrow_vulkan_surface_smoke PRIVATE cxx_std_17)
target_include_directories(sparrow_vulkan_surface_smoke PRIVATE "${vulkan_backend_private_include}")
target_link_libraries(sparrow_vulkan_surface_smoke PRIVATE sparrow::backend_vulkan Vulkan::Vulkan)
sparrow_enable_warnings(sparrow_vulkan_surface_smoke)
add_test(NAME vulkan.surface-smoke COMMAND sparrow_vulkan_surface_smoke)
set_tests_properties(vulkan.surface-smoke PROPERTIES LABELS "integration;gpu;smoke" TIMEOUT 30)

add_test(
    NAME architecture.vulkan-boundary
    COMMAND
        ${CMAKE_COMMAND}
        -DSPARROW_SOURCE_DIR=${PROJECT_SOURCE_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CMake/CheckVulkanBoundary.cmake
)
set_tests_properties(architecture.vulkan-boundary PROPERTIES LABELS "architecture")

add_executable(sparrow_vulkan_device_selector
    Backends/Vulkan/DeviceSelectorTests.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_vulkan_device_selector PRIVATE cxx_std_17)
target_include_directories(sparrow_vulkan_device_selector PRIVATE "${vulkan_backend_private_include}")
target_link_libraries(sparrow_vulkan_device_selector PRIVATE sparrow::backend_vulkan Vulkan::Vulkan)
sparrow_enable_warnings(sparrow_vulkan_device_selector)
add_test(NAME vulkan.device-selector COMMAND sparrow_vulkan_device_selector)
set_tests_properties(vulkan.device-selector PROPERTIES LABELS "unit")

add_executable(sparrow_vulkan_queue_planner
    Backends/Vulkan/QueuePlannerTests.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_vulkan_queue_planner PRIVATE cxx_std_17)
target_include_directories(sparrow_vulkan_queue_planner PRIVATE "${vulkan_backend_private_include}")
target_link_libraries(sparrow_vulkan_queue_planner PRIVATE sparrow::backend_vulkan Vulkan::Vulkan)
sparrow_enable_warnings(sparrow_vulkan_queue_planner)
add_test(NAME vulkan.queue-planner COMMAND sparrow_vulkan_queue_planner)
set_tests_properties(vulkan.queue-planner PROPERTIES LABELS "unit")

add_executable(sparrow_vulkan_device_lifecycle
    Backends/Vulkan/DeviceLifecycleTests.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_vulkan_device_lifecycle PRIVATE cxx_std_17)
target_include_directories(sparrow_vulkan_device_lifecycle PRIVATE "${vulkan_backend_private_include}")
target_link_libraries(sparrow_vulkan_device_lifecycle PRIVATE sparrow::backend_vulkan Vulkan::Vulkan)
sparrow_enable_warnings(sparrow_vulkan_device_lifecycle)
add_test(NAME vulkan.device-lifecycle COMMAND sparrow_vulkan_device_lifecycle)
set_tests_properties(vulkan.device-lifecycle PROPERTIES LABELS "unit")

add_executable(sparrow_vulkan_device_smoke
    Backends/Vulkan/VulkanDeviceSmoke.cpp
)
target_compile_features(sparrow_vulkan_device_smoke PRIVATE cxx_std_17)
target_include_directories(sparrow_vulkan_device_smoke PRIVATE "${vulkan_backend_private_include}")
target_link_libraries(sparrow_vulkan_device_smoke PRIVATE sparrow::backend_vulkan Vulkan::Vulkan)
sparrow_enable_warnings(sparrow_vulkan_device_smoke)
add_test(NAME vulkan.device-smoke COMMAND sparrow_vulkan_device_smoke)
set_tests_properties(vulkan.device-smoke PROPERTIES LABELS "integration;gpu;smoke" TIMEOUT 30)

add_executable(sparrow_vulkan_swapchain_selector
    Backends/Vulkan/SwapchainSelectorTests.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_vulkan_swapchain_selector PRIVATE cxx_std_17)
target_include_directories(sparrow_vulkan_swapchain_selector PRIVATE "${vulkan_backend_private_include}")
target_link_libraries(sparrow_vulkan_swapchain_selector PRIVATE sparrow::backend_vulkan Vulkan::Vulkan)
sparrow_enable_warnings(sparrow_vulkan_swapchain_selector)
add_test(NAME vulkan.swapchain-selector COMMAND sparrow_vulkan_swapchain_selector)
set_tests_properties(vulkan.swapchain-selector PROPERTIES LABELS "unit")

add_executable(sparrow_vulkan_swapchain_lifecycle
    Backends/Vulkan/SwapchainLifecycleTests.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_vulkan_swapchain_lifecycle PRIVATE cxx_std_17)
target_include_directories(sparrow_vulkan_swapchain_lifecycle PRIVATE "${vulkan_backend_private_include}")
target_link_libraries(sparrow_vulkan_swapchain_lifecycle PRIVATE sparrow::backend_vulkan Vulkan::Vulkan)
sparrow_enable_warnings(sparrow_vulkan_swapchain_lifecycle)
add_test(NAME vulkan.swapchain-lifecycle COMMAND sparrow_vulkan_swapchain_lifecycle)
set_tests_properties(vulkan.swapchain-lifecycle PROPERTIES LABELS "unit")

add_executable(sparrow_vulkan_swapchain_status
    Backends/Vulkan/SwapchainStatusTests.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_vulkan_swapchain_status PRIVATE cxx_std_17)
target_include_directories(sparrow_vulkan_swapchain_status PRIVATE "${vulkan_backend_private_include}")
target_link_libraries(sparrow_vulkan_swapchain_status PRIVATE sparrow::backend_vulkan Vulkan::Vulkan)
sparrow_enable_warnings(sparrow_vulkan_swapchain_status)
add_test(NAME vulkan.swapchain-status COMMAND sparrow_vulkan_swapchain_status)
set_tests_properties(vulkan.swapchain-status PROPERTIES LABELS "unit")

add_executable(sparrow_vulkan_swapchain_smoke
    Backends/Vulkan/VulkanSwapchainSmoke.cpp
)
target_compile_features(sparrow_vulkan_swapchain_smoke PRIVATE cxx_std_17)
target_include_directories(sparrow_vulkan_swapchain_smoke PRIVATE "${vulkan_backend_private_include}")
target_link_libraries(sparrow_vulkan_swapchain_smoke PRIVATE sparrow::backend_vulkan Vulkan::Vulkan)
sparrow_enable_warnings(sparrow_vulkan_swapchain_smoke)
add_test(NAME vulkan.swapchain-smoke COMMAND sparrow_vulkan_swapchain_smoke)
set_tests_properties(vulkan.swapchain-smoke PROPERTIES LABELS "integration;gpu;smoke" TIMEOUT 30)

add_executable(sparrow_rhi_command_contract
    RHI/CommandContractTests.cpp
    Fakes/RHI/FakeDevice.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_rhi_command_contract PRIVATE cxx_std_17)
target_link_libraries(sparrow_rhi_command_contract PRIVATE sparrow::rhi)
sparrow_enable_warnings(sparrow_rhi_command_contract)
add_test(NAME rhi.command-contract COMMAND sparrow_rhi_command_contract)
set_tests_properties(rhi.command-contract PROPERTIES LABELS "unit")

add_executable(sparrow_vulkan_command_tests
    Backends/Vulkan/VulkanCommandTests.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_vulkan_command_tests PRIVATE cxx_std_17)
target_include_directories(sparrow_vulkan_command_tests PRIVATE "${vulkan_backend_private_include}")
target_link_libraries(sparrow_vulkan_command_tests PRIVATE sparrow::backend_vulkan Vulkan::Vulkan)
sparrow_enable_warnings(sparrow_vulkan_command_tests)
add_test(NAME vulkan.command-lifecycle COMMAND sparrow_vulkan_command_tests)
set_tests_properties(vulkan.command-lifecycle PROPERTIES LABELS "unit")

add_executable(sparrow_vulkan_command_submit_smoke
    Backends/Vulkan/VulkanCommandSubmitSmoke.cpp
)
target_compile_features(sparrow_vulkan_command_submit_smoke PRIVATE cxx_std_17)
target_include_directories(sparrow_vulkan_command_submit_smoke PRIVATE "${vulkan_backend_private_include}")
target_link_libraries(sparrow_vulkan_command_submit_smoke PRIVATE sparrow::backend_vulkan Vulkan::Vulkan)
sparrow_enable_warnings(sparrow_vulkan_command_submit_smoke)
add_test(NAME vulkan.command-submit-smoke COMMAND sparrow_vulkan_command_submit_smoke)
set_tests_properties(vulkan.command-submit-smoke PROPERTIES LABELS "integration;gpu;smoke" TIMEOUT 30)

# --- Shader build pipeline (P1.C10) ---

add_test(NAME shader.sources
    COMMAND ${CMAKE_COMMAND} -DSPARROW_SOURCE_DIR=${PROJECT_SOURCE_DIR} -P ${CMAKE_CURRENT_SOURCE_DIR}/CMake/CheckShaderSources.cmake)
set_tests_properties(shader.sources PROPERTIES LABELS "shader")

add_test(NAME shader.compiler-missing
    COMMAND ${CMAKE_COMMAND} -DSPARROW_SOURCE_DIR=${PROJECT_SOURCE_DIR} -P ${CMAKE_CURRENT_SOURCE_DIR}/CMake/CheckShaderCompilerMissing.cmake)
set_tests_properties(shader.compiler-missing PROPERTIES LABELS "shader" TIMEOUT 180)

add_test(NAME shader.incremental
    COMMAND ${CMAKE_COMMAND} -DSPARROW_BINARY_DIR=${CMAKE_BINARY_DIR} -DCONFIG=$<CONFIG> -P ${CMAKE_CURRENT_SOURCE_DIR}/CMake/CheckShaderIncremental.cmake)
set_tests_properties(shader.incremental PROPERTIES LABELS "shader" TIMEOUT 180)

add_test(NAME shader.failure
    COMMAND ${CMAKE_COMMAND} -DSPARROW_SOURCE_DIR=${PROJECT_SOURCE_DIR} -DSPARROW_GLSLC_EXECUTABLE=${SPARROW_GLSLC_EXECUTABLE} -P ${CMAKE_CURRENT_SOURCE_DIR}/CMake/CheckShaderFailure.cmake)
set_tests_properties(shader.failure PROPERTIES LABELS "shader")

add_test(NAME shader.layout
    COMMAND ${CMAKE_COMMAND} -DSPARROW_BINARY_DIR=${CMAKE_BINARY_DIR} -DCONFIG=$<CONFIG> -P ${CMAKE_CURRENT_SOURCE_DIR}/CMake/CheckShaderLayout.cmake)
set_tests_properties(shader.layout PROPERTIES LABELS "shader")

add_executable(sparrow_rhi_buffer_contract
    RHI/BufferContractTests.cpp
    Fakes/RHI/FakeDevice.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_rhi_buffer_contract PRIVATE cxx_std_17)
target_link_libraries(sparrow_rhi_buffer_contract PRIVATE sparrow::rhi)
sparrow_enable_warnings(sparrow_rhi_buffer_contract)
add_test(NAME rhi.buffer-contract COMMAND sparrow_rhi_buffer_contract)
set_tests_properties(rhi.buffer-contract PROPERTIES LABELS "unit")

add_executable(sparrow_phase2_texture_resources
    RHI/TextureResourcesTests.cpp
    Fakes/RHI/FakeDevice.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_phase2_texture_resources PRIVATE cxx_std_17)
target_include_directories(sparrow_phase2_texture_resources PRIVATE "${vulkan_backend_private_include}")
target_link_libraries(sparrow_phase2_texture_resources PRIVATE sparrow::backend_vulkan Vulkan::Vulkan)
sparrow_enable_warnings(sparrow_phase2_texture_resources)
add_test(NAME rhi.texture-resources COMMAND sparrow_phase2_texture_resources)
set_tests_properties(rhi.texture-resources PROPERTIES LABELS "unit;contract")

add_executable(sparrow_phase2_sampler_resources
    RHI/SamplerResourcesTests.cpp
    Fakes/RHI/FakeDevice.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_phase2_sampler_resources PRIVATE cxx_std_17)
target_include_directories(sparrow_phase2_sampler_resources PRIVATE "${vulkan_backend_private_include}")
target_link_libraries(sparrow_phase2_sampler_resources PRIVATE sparrow::backend_vulkan Vulkan::Vulkan)
sparrow_enable_warnings(sparrow_phase2_sampler_resources)
add_test(NAME rhi.sampler-resources COMMAND sparrow_phase2_sampler_resources)
set_tests_properties(rhi.sampler-resources PROPERTIES LABELS "unit;contract")

add_executable(sparrow_phase2_render_targets
    RHI/RenderTargetsTests.cpp
    Fakes/RHI/FakeDevice.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_phase2_render_targets PRIVATE cxx_std_17)
target_link_libraries(sparrow_phase2_render_targets PRIVATE sparrow::rhi)
sparrow_enable_warnings(sparrow_phase2_render_targets)
add_test(NAME rhi.render-targets COMMAND sparrow_phase2_render_targets)
set_tests_properties(rhi.render-targets PROPERTIES LABELS "unit;contract")

add_executable(sparrow_phase2_resource_views
    RHI/ResourceViewsTests.cpp
    Fakes/RHI/FakeDevice.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_phase2_resource_views PRIVATE cxx_std_17)
target_include_directories(sparrow_phase2_resource_views PRIVATE "${vulkan_backend_private_include}")
target_link_libraries(sparrow_phase2_resource_views PRIVATE sparrow::backend_vulkan Vulkan::Vulkan)
sparrow_enable_warnings(sparrow_phase2_resource_views)
add_test(NAME rhi.resource-views COMMAND sparrow_phase2_resource_views)
set_tests_properties(rhi.resource-views PROPERTIES LABELS "unit;contract")

add_executable(sparrow_phase2_gpu_memory_allocator
    RHI/GpuMemoryAllocatorTests.cpp
    Fakes/RHI/FakeDevice.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_phase2_gpu_memory_allocator PRIVATE cxx_std_17)
target_include_directories(sparrow_phase2_gpu_memory_allocator PRIVATE "${vulkan_backend_private_include}")
target_link_libraries(sparrow_phase2_gpu_memory_allocator PRIVATE sparrow::backend_vulkan Vulkan::Vulkan)
sparrow_enable_warnings(sparrow_phase2_gpu_memory_allocator)
add_test(NAME rhi.gpu-memory-allocator COMMAND sparrow_phase2_gpu_memory_allocator)
set_tests_properties(rhi.gpu-memory-allocator PROPERTIES LABELS "unit;contract")

add_executable(sparrow_phase2_resource_upload
    RHI/ResourceUploadTests.cpp
    Fakes/RHI/FakeDevice.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_phase2_resource_upload PRIVATE cxx_std_17)
target_include_directories(sparrow_phase2_resource_upload PRIVATE "${vulkan_backend_private_include}")
target_link_libraries(sparrow_phase2_resource_upload PRIVATE sparrow::backend_vulkan Vulkan::Vulkan)
sparrow_enable_warnings(sparrow_phase2_resource_upload)
add_test(NAME rhi.resource-upload-queue COMMAND sparrow_phase2_resource_upload)
set_tests_properties(rhi.resource-upload-queue PROPERTIES LABELS "unit;contract")

add_executable(sparrow_phase2_resource_barriers
    RHI/ResourceBarriersTests.cpp
    Fakes/RHI/FakeDevice.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_phase2_resource_barriers PRIVATE cxx_std_17)
target_include_directories(sparrow_phase2_resource_barriers PRIVATE "${vulkan_backend_private_include}")
target_link_libraries(sparrow_phase2_resource_barriers PRIVATE sparrow::backend_vulkan Vulkan::Vulkan)
sparrow_enable_warnings(sparrow_phase2_resource_barriers)
add_test(NAME rhi.resource-barriers COMMAND sparrow_phase2_resource_barriers)
set_tests_properties(rhi.resource-barriers PROPERTIES LABELS "unit;contract")

add_executable(sparrow_phase2_multi_frame_contexts
    RHI/MultiFrameContextsTests.cpp
    Fakes/RHI/FakeDevice.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_phase2_multi_frame_contexts PRIVATE cxx_std_17)
target_link_libraries(sparrow_phase2_multi_frame_contexts PRIVATE sparrow::renderer)
sparrow_enable_warnings(sparrow_phase2_multi_frame_contexts)
add_test(NAME rhi.multi-frame-contexts COMMAND sparrow_phase2_multi_frame_contexts)
set_tests_properties(rhi.multi-frame-contexts PROPERTIES LABELS "unit;contract")

add_executable(sparrow_phase2_binding_layouts
    RHI/BindingLayoutsTests.cpp
    Fakes/RHI/FakeDevice.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_phase2_binding_layouts PRIVATE cxx_std_17)
target_include_directories(sparrow_phase2_binding_layouts PRIVATE "${vulkan_backend_private_include}")
target_link_libraries(sparrow_phase2_binding_layouts PRIVATE sparrow::backend_vulkan Vulkan::Vulkan)
sparrow_enable_warnings(sparrow_phase2_binding_layouts)
add_test(NAME rhi.binding-layouts COMMAND sparrow_phase2_binding_layouts)
set_tests_properties(rhi.binding-layouts PROPERTIES LABELS "unit;contract")

add_executable(sparrow_phase2_resource_bindings
    RHI/ResourceBindingsTests.cpp
    Fakes/RHI/FakeDevice.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_phase2_resource_bindings PRIVATE cxx_std_17)
target_include_directories(sparrow_phase2_resource_bindings PRIVATE "${vulkan_backend_private_include}")
target_link_libraries(sparrow_phase2_resource_bindings PRIVATE sparrow::backend_vulkan Vulkan::Vulkan)
sparrow_enable_warnings(sparrow_phase2_resource_bindings)
add_test(NAME rhi.resource-bindings COMMAND sparrow_phase2_resource_bindings)
set_tests_properties(rhi.resource-bindings PROPERTIES LABELS "unit;contract")

set(descriptor_smoke_vert "${CMAKE_CURRENT_BINARY_DIR}/DescriptorDraw.vert.spv")
set(descriptor_smoke_frag "${CMAKE_CURRENT_BINARY_DIR}/DescriptorDraw.frag.spv")
sparrow_compile_shader("${CMAKE_CURRENT_SOURCE_DIR}/Shaders/DescriptorDraw.vert" vert "${descriptor_smoke_vert}")
sparrow_compile_shader("${CMAKE_CURRENT_SOURCE_DIR}/Shaders/DescriptorDraw.frag" frag "${descriptor_smoke_frag}")
add_custom_target(sparrow_descriptor_smoke_shaders DEPENDS "${descriptor_smoke_vert}" "${descriptor_smoke_frag}")
add_executable(sparrow_vulkan_descriptor_draw_smoke Backends/Vulkan/DescriptorDrawSmoke.cpp)
target_compile_features(sparrow_vulkan_descriptor_draw_smoke PRIVATE cxx_std_17)
target_include_directories(sparrow_vulkan_descriptor_draw_smoke PRIVATE "${vulkan_backend_private_include}")
target_link_libraries(sparrow_vulkan_descriptor_draw_smoke PRIVATE sparrow::backend_vulkan Vulkan::Vulkan)
sparrow_enable_warnings(sparrow_vulkan_descriptor_draw_smoke)
add_dependencies(sparrow_vulkan_descriptor_draw_smoke sparrow_descriptor_smoke_shaders)
add_test(NAME vulkan.descriptor-draw-smoke COMMAND sparrow_vulkan_descriptor_draw_smoke
    "${descriptor_smoke_vert}" "${descriptor_smoke_frag}")
set_tests_properties(vulkan.descriptor-draw-smoke PROPERTIES LABELS "integration;gpu;smoke" TIMEOUT 30)
add_test(NAME vulkan.upload-barrier-smoke COMMAND sparrow_vulkan_descriptor_draw_smoke
    "${descriptor_smoke_vert}" "${descriptor_smoke_frag}" --upload-readback)
set_tests_properties(vulkan.upload-barrier-smoke PROPERTIES LABELS "integration;gpu;smoke" TIMEOUT 30)

add_executable(sparrow_vulkan_offscreen_render_smoke
    Backends/Vulkan/OffscreenRenderSmoke.cpp
)
target_compile_features(sparrow_vulkan_offscreen_render_smoke PRIVATE cxx_std_17)
target_include_directories(sparrow_vulkan_offscreen_render_smoke PRIVATE "${vulkan_backend_private_include}")
target_link_libraries(sparrow_vulkan_offscreen_render_smoke PRIVATE sparrow::backend_vulkan Vulkan::Vulkan)
sparrow_enable_warnings(sparrow_vulkan_offscreen_render_smoke)
add_test(NAME vulkan.offscreen-render-smoke COMMAND sparrow_vulkan_offscreen_render_smoke)
set_tests_properties(vulkan.offscreen-render-smoke PROPERTIES LABELS "integration;gpu;smoke" TIMEOUT 30)

add_executable(sparrow_vulkan_buffer_tests
    Backends/Vulkan/VulkanBufferTests.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_vulkan_buffer_tests PRIVATE cxx_std_17)
target_include_directories(sparrow_vulkan_buffer_tests PRIVATE "${vulkan_backend_private_include}")
target_link_libraries(sparrow_vulkan_buffer_tests PRIVATE sparrow::backend_vulkan Vulkan::Vulkan)
sparrow_enable_warnings(sparrow_vulkan_buffer_tests)
add_test(NAME vulkan.buffer-tests COMMAND sparrow_vulkan_buffer_tests)
set_tests_properties(vulkan.buffer-tests PROPERTIES LABELS "unit")

add_executable(sparrow_vulkan_buffer_smoke
    Backends/Vulkan/VulkanBufferSmoke.cpp
)
target_compile_features(sparrow_vulkan_buffer_smoke PRIVATE cxx_std_17)
target_include_directories(sparrow_vulkan_buffer_smoke PRIVATE "${vulkan_backend_private_include}")
target_link_libraries(sparrow_vulkan_buffer_smoke PRIVATE sparrow::backend_vulkan Vulkan::Vulkan)
sparrow_enable_warnings(sparrow_vulkan_buffer_smoke)
add_test(NAME vulkan.buffer-smoke COMMAND sparrow_vulkan_buffer_smoke)
set_tests_properties(vulkan.buffer-smoke PROPERTIES LABELS "integration;gpu;smoke" TIMEOUT 30)

add_executable(sparrow_rhi_graphics_pipeline
    RHI/GraphicsPipelineTests.cpp
    Fakes/RHI/FakeDevice.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_rhi_graphics_pipeline PRIVATE cxx_std_17)
target_link_libraries(sparrow_rhi_graphics_pipeline PRIVATE sparrow::rhi)
sparrow_enable_warnings(sparrow_rhi_graphics_pipeline)
add_test(NAME rhi.graphics-pipeline COMMAND sparrow_rhi_graphics_pipeline)
set_tests_properties(rhi.graphics-pipeline PROPERTIES LABELS "unit")

add_executable(sparrow_vulkan_pipeline_tests
    Backends/Vulkan/VulkanPipelineTests.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_vulkan_pipeline_tests PRIVATE cxx_std_17)
target_include_directories(sparrow_vulkan_pipeline_tests PRIVATE "${vulkan_backend_private_include}")
target_link_libraries(sparrow_vulkan_pipeline_tests PRIVATE sparrow::backend_vulkan Vulkan::Vulkan)
sparrow_enable_warnings(sparrow_vulkan_pipeline_tests)
add_test(NAME vulkan.graphics-pipeline COMMAND sparrow_vulkan_pipeline_tests)
set_tests_properties(vulkan.graphics-pipeline PROPERTIES LABELS "unit")

add_executable(sparrow_vulkan_pipeline_smoke
    Backends/Vulkan/VulkanPipelineSmoke.cpp
)
target_compile_features(sparrow_vulkan_pipeline_smoke PRIVATE cxx_std_17)
target_include_directories(sparrow_vulkan_pipeline_smoke PRIVATE "${vulkan_backend_private_include}")
target_link_libraries(sparrow_vulkan_pipeline_smoke PRIVATE sparrow::backend_vulkan Vulkan::Vulkan)
sparrow_enable_warnings(sparrow_vulkan_pipeline_smoke)
add_dependencies(sparrow_vulkan_pipeline_smoke sparrow_shaders)
add_test(NAME vulkan.pipeline-smoke COMMAND sparrow_vulkan_pipeline_smoke)
set_tests_properties(vulkan.pipeline-smoke PROPERTIES
    WORKING_DIRECTORY "$<TARGET_FILE_DIR:sparrow_vulkan_pipeline_smoke>"
    LABELS "integration;gpu;smoke"
    TIMEOUT 30)

add_executable(sparrow_renderer_tests
    Renderer/RendererTests.cpp
    Fakes/RHI/FakeDevice.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_renderer_tests PRIVATE cxx_std_17)
target_link_libraries(sparrow_renderer_tests PRIVATE sparrow::renderer)
sparrow_enable_warnings(sparrow_renderer_tests)
add_test(NAME renderer.frame-state COMMAND sparrow_renderer_tests)
set_tests_properties(renderer.frame-state PROPERTIES LABELS "unit")

add_executable(sparrow_vulkan_empty_frame_smoke
    Backends/Vulkan/VulkanEmptyFrameSmoke.cpp
)
target_compile_features(sparrow_vulkan_empty_frame_smoke PRIVATE cxx_std_17)
target_include_directories(sparrow_vulkan_empty_frame_smoke PRIVATE "${vulkan_backend_private_include}")
target_link_libraries(sparrow_vulkan_empty_frame_smoke PRIVATE sparrow::renderer sparrow::backend_vulkan Vulkan::Vulkan)
sparrow_enable_warnings(sparrow_vulkan_empty_frame_smoke)
add_test(NAME renderer.vulkan-empty-frame-smoke COMMAND sparrow_vulkan_empty_frame_smoke)
set_tests_properties(renderer.vulkan-empty-frame-smoke PROPERTIES LABELS "integration;gpu;smoke" TIMEOUT 30)

add_executable(sparrow_mvp_triangle_smoke
    Applications/MvpTriangleSmoke.cpp
)
target_compile_features(sparrow_mvp_triangle_smoke PRIVATE cxx_std_17)
target_include_directories(sparrow_mvp_triangle_smoke PRIVATE "${vulkan_backend_private_include}")
target_link_libraries(sparrow_mvp_triangle_smoke PRIVATE sparrow::renderer sparrow::backend_vulkan Vulkan::Vulkan)
sparrow_enable_warnings(sparrow_mvp_triangle_smoke)
add_dependencies(sparrow_mvp_triangle_smoke sparrow_shaders)
add_test(NAME application.mvp-triangle-smoke COMMAND sparrow_mvp_triangle_smoke)
set_tests_properties(application.mvp-triangle-smoke PROPERTIES
    WORKING_DIRECTORY "$<TARGET_FILE_DIR:sparrow_mvp_triangle_smoke>"
    LABELS "integration;gpu;smoke"
    TIMEOUT 30)

add_test(NAME application.backend-leak
    COMMAND ${CMAKE_COMMAND} -DSPARROW_SOURCE_DIR=${PROJECT_SOURCE_DIR} -P ${CMAKE_CURRENT_SOURCE_DIR}/CMake/CheckApplicationBackendLeak.cmake)
set_tests_properties(application.backend-leak PROPERTIES LABELS "architecture")

add_executable(sparrow_renderer_resize_tests
    Renderer/ResizeTests.cpp
    Fakes/RHI/FakeDevice.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_renderer_resize_tests PRIVATE cxx_std_17)
target_link_libraries(sparrow_renderer_resize_tests PRIVATE sparrow::renderer)
sparrow_enable_warnings(sparrow_renderer_resize_tests)
add_test(NAME renderer.resize COMMAND sparrow_renderer_resize_tests)
set_tests_properties(renderer.resize PROPERTIES LABELS "unit")

add_executable(sparrow_resize_smoke
    Applications/ResizeSmoke.cpp
)
target_compile_features(sparrow_resize_smoke PRIVATE cxx_std_17)
target_include_directories(sparrow_resize_smoke PRIVATE "${vulkan_backend_private_include}")
target_link_libraries(sparrow_resize_smoke PRIVATE sparrow::renderer sparrow::backend_vulkan Vulkan::Vulkan)
sparrow_enable_warnings(sparrow_resize_smoke)
add_dependencies(sparrow_resize_smoke sparrow_shaders)
add_test(NAME application.resize-smoke COMMAND sparrow_resize_smoke)
set_tests_properties(application.resize-smoke PROPERTIES
    WORKING_DIRECTORY "$<TARGET_FILE_DIR:sparrow_resize_smoke>"
    LABELS "integration;gpu;smoke"
    TIMEOUT 45)

add_test(NAME application.sandbox-1-frames COMMAND $<TARGET_FILE:SandBox> --frames 1)
set_tests_properties(application.sandbox-1-frames PROPERTIES
    WORKING_DIRECTORY "$<TARGET_FILE_DIR:SandBox>"
    LABELS "integration;gpu;smoke"
    TIMEOUT 30)

add_test(NAME application.sandbox-300-frames COMMAND $<TARGET_FILE:SandBox> --frames 300)
set_tests_properties(application.sandbox-300-frames PROPERTIES
    WORKING_DIRECTORY "$<TARGET_FILE_DIR:SandBox>"
    LABELS "integration;gpu;smoke"
    TIMEOUT 120)

# --- Install layout & packaging (P1.C17) ---

add_executable(sparrow_asset_root_tests
    Applications/AssetRootTests.cpp
    TestSupport/TestMain.cpp
)
target_compile_features(sparrow_asset_root_tests PRIVATE cxx_std_17)
sparrow_enable_warnings(sparrow_asset_root_tests)
add_test(NAME application.asset-root COMMAND sparrow_asset_root_tests)
set_tests_properties(application.asset-root PROPERTIES LABELS "unit")

add_test(NAME install.layout
    COMMAND ${CMAKE_COMMAND}
        -DSPARROW_BINARY_DIR=${CMAKE_BINARY_DIR}
        -DCONFIG=$<CONFIG>
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CMake/CheckInstallLayout.cmake)
set_tests_properties(install.layout PROPERTIES LABELS "install" TIMEOUT 300)

add_test(NAME install.consumer
    COMMAND ${CMAKE_COMMAND}
        -DSPARROW_BINARY_DIR=${CMAKE_BINARY_DIR}
        -DSPARROW_SOURCE_DIR=${PROJECT_SOURCE_DIR}
        -DCONFIG=$<CONFIG>
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CMake/CheckInstallConsumer.cmake)
set_tests_properties(install.consumer PROPERTIES LABELS "install" TIMEOUT 300)

add_test(NAME install.missing-asset
    COMMAND ${CMAKE_COMMAND}
        -DSPARROW_BINARY_DIR=${CMAKE_BINARY_DIR}
        -DCONFIG=$<CONFIG>
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CMake/CheckInstallMissingAsset.cmake)
set_tests_properties(install.missing-asset PROPERTIES LABELS "install;gpu" TIMEOUT 300)

add_test(NAME package.zip
    COMMAND ${CMAKE_COMMAND}
        -DSPARROW_BINARY_DIR=${CMAKE_BINARY_DIR}
        -DCONFIG=$<CONFIG>
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CMake/CheckPackage.cmake)
set_tests_properties(package.zip PROPERTIES LABELS "package" TIMEOUT 600)
