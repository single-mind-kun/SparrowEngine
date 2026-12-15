#include "VulkanPipeline.h"
#include "VulkanShaderModule.h"

#include "../../Fakes/Vulkan/FakeVulkanPipelineApi.h"
#include "../../TestSupport/TestHarness.h"

#include <vulkan/vulkan.h>

#include <cstddef>
#include <cstring>
#include <memory>
#include <vector>

namespace {

std::vector<std::byte> ValidSpirv() {
    std::uint32_t magic = 0x07230203u;
    std::vector<std::byte> code(4);
    std::memcpy(code.data(), &magic, 4);
    return code;
}

}  // namespace

SP_TEST(vulkan_shader_is_destroyed_once) {
    sparrow::test::FakeVulkanPipelineApi api;
    auto code = ValidSpirv();
    {
        auto shader = sparrow::vulkan::VulkanShaderModule::Create(api, reinterpret_cast<VkDevice>(0x1), {sparrow::rhi::ShaderStage::Vertex, code.data(), code.size()}).Value();
        SP_CHECK(shader->IsValid());
    }
    SP_CHECK(api.destroyCalls == 1);
}

SP_TEST(vulkan_pipeline_uses_dynamic_rendering_color_format) {
    sparrow::test::FakeVulkanPipelineApi api;
    auto code = ValidSpirv();
    auto vertex = sparrow::vulkan::VulkanShaderModule::Create(api, reinterpret_cast<VkDevice>(0x1), {sparrow::rhi::ShaderStage::Vertex, code.data(), code.size()}).Value();
    auto fragment = sparrow::vulkan::VulkanShaderModule::Create(api, reinterpret_cast<VkDevice>(0x1), {sparrow::rhi::ShaderStage::Fragment, code.data(), code.size()}).Value();
    sparrow::rhi::GraphicsPipelineDesc desc;
    desc.vertex = vertex.get();
    desc.fragment = fragment.get();
    desc.bindings = {{0, 20}};
    desc.attributes = {{0, 0, sparrow::rhi::VertexFormat::Float2, 0}, {1, 0, sparrow::rhi::VertexFormat::Float3, 8}};
    desc.colorFormat = sparrow::rhi::ColorFormat::Bgra8Srgb;
    auto pipeline = sparrow::vulkan::VulkanPipeline::Create(api, reinterpret_cast<VkDevice>(0x1), desc, VK_FORMAT_B8G8R8A8_SRGB).Value();
    SP_CHECK(pipeline && api.colorAttachmentFormat == VK_FORMAT_B8G8R8A8_SRGB);
}
