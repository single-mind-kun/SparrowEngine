#include "VulkanInstance.h"

#include "../../Fakes/Vulkan/FakeVulkanInstanceApi.h"
#include "../../TestSupport/TestHarness.h"

#include <string>

SP_TEST(instance_reports_exact_missing_extension) {
    sparrow::test::FakeVulkanInstanceApi api;
    api.extensions = {VK_KHR_SURFACE_EXTENSION_NAME};
    auto result = sparrow::vulkan::VulkanInstance::Create(api, {VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME}, false);
    SP_CHECK(!result && result.ErrorValue().message.find("VK_KHR_win32_surface") != std::string::npos);
}

SP_TEST(instance_requests_api_1_3) {
    sparrow::test::FakeVulkanInstanceApi api = sparrow::test::FullyCapableApi();
    auto instance = sparrow::vulkan::VulkanInstance::Create(api, sparrow::test::RequiredExtensions(), false);
    SP_CHECK(instance && api.requestedApiVersion == VK_API_VERSION_1_3);
}

SP_TEST(instance_reports_missing_validation_layer) {
    sparrow::test::FakeVulkanInstanceApi api = sparrow::test::FullyCapableApi();
    api.layers.clear();
    auto result = sparrow::vulkan::VulkanInstance::Create(api, sparrow::test::RequiredExtensions(), true);
    SP_CHECK(!result && result.ErrorValue().message.find("VK_LAYER_KHRONOS_validation") != std::string::npos);
}

SP_TEST(instance_propagates_vk_result_failure) {
    sparrow::test::FakeVulkanInstanceApi api = sparrow::test::FullyCapableApi();
    api.createInstanceResult = VK_ERROR_INITIALIZATION_FAILED;
    auto result = sparrow::vulkan::VulkanInstance::Create(api, sparrow::test::RequiredExtensions(), false);
    SP_CHECK(!result && result.ErrorValue().code == sparrow::ErrorCode::BackendFailure);
}
