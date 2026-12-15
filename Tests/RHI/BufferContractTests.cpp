#include <Sparrow/RHI/Buffer.h>

#include "../Fakes/RHI/FakeDevice.h"
#include "../TestSupport/TestHarness.h"

#include <cstddef>

SP_TEST(buffer_desc_rejects_zero_size) {
    auto r = sparrow::rhi::ValidateBufferDesc({0, sparrow::rhi::BufferUsage::Vertex, sparrow::rhi::MemoryAccess::CpuToGpu});
    SP_CHECK(!r && r.ErrorValue().code == sparrow::ErrorCode::InvalidArgument);
}

SP_TEST(buffer_desc_rejects_empty_usage) {
    auto r = sparrow::rhi::ValidateBufferDesc({60, sparrow::rhi::BufferUsage::None, sparrow::rhi::MemoryAccess::CpuToGpu});
    SP_CHECK(!r && r.ErrorValue().code == sparrow::ErrorCode::InvalidArgument);
}

SP_TEST(buffer_desc_accepts_mvp_vertex_buffer) {
    SP_CHECK(sparrow::rhi::ValidateBufferDesc({60, sparrow::rhi::BufferUsage::Vertex, sparrow::rhi::MemoryAccess::CpuToGpu}));
}

SP_TEST(fake_buffer_upload_is_all_or_nothing) {
    sparrow::test::FakeDevice device;
    auto b = device.CreateBuffer({4, sparrow::rhi::BufferUsage::Vertex, sparrow::rhi::MemoryAccess::CpuToGpu}).Value();
    const std::byte initial[]{std::byte{1}, std::byte{2}};
    SP_CHECK(b->Upload(1, initial, 2));
    auto* fake = static_cast<sparrow::test::FakeBuffer*>(b.get());
    const auto before = fake->Bytes();
    const std::byte tooLarge[]{std::byte{9}, std::byte{9}, std::byte{9}, std::byte{9}};
    SP_CHECK(!b->Upload(2, tooLarge, 4));
    SP_CHECK(fake->Bytes() == before);
}

SP_TEST(fake_buffer_upload_out_of_range) {
    sparrow::test::FakeDevice device;
    auto b = device.CreateBuffer({4, sparrow::rhi::BufferUsage::Vertex, sparrow::rhi::MemoryAccess::CpuToGpu}).Value();
    const std::byte data[]{std::byte{1}, std::byte{2}, std::byte{3}, std::byte{4}, std::byte{5}};
    auto r = b->Upload(0, data, 5);
    SP_CHECK(!r && r.ErrorValue().code == sparrow::ErrorCode::OutOfRange);
}
