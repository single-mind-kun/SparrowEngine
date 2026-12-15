#include <Sparrow/RHI/CommandList.h>
#include <Sparrow/RHI/QueueSubmit.h>

#include "../Fakes/RHI/FakeDevice.h"
#include "../TestSupport/TestHarness.h"

SP_TEST(command_list_follows_reset_begin_end) {
    sparrow::test::FakeDevice device;
    auto c = device.CreateCommandList().Value();
    SP_CHECK(c->Reset() && c->Begin() && c->End());
    SP_CHECK(c->State() == sparrow::rhi::CommandListState::Executable);
}

SP_TEST(command_list_rejects_duplicate_begin) {
    sparrow::test::FakeDevice device;
    auto c = device.CreateCommandList().Value();
    c->Begin();
    auto r = c->Begin();
    SP_CHECK(!r && r.ErrorValue().code == sparrow::ErrorCode::InvalidState);
}

SP_TEST(submit_rejects_recording_list) {
    sparrow::test::FakeDevice device;
    auto c = device.CreateCommandList().Value();
    c->Begin();
    auto queue = device.CreateQueue();
    sparrow::rhi::QueueSubmitDesc desc;
    desc.commandLists = {c.get()};
    auto r = queue->Submit(desc);
    SP_CHECK(!r && r.ErrorValue().code == sparrow::ErrorCode::InvalidState);
}

SP_TEST(submit_rejects_empty_batch) {
    sparrow::test::FakeDevice device;
    auto queue = device.CreateQueue();
    auto r = queue->Submit({});
    SP_CHECK(!r && r.ErrorValue().code == sparrow::ErrorCode::InvalidArgument);
}

SP_TEST(submit_rejects_foreign_sync) {
    sparrow::test::FakeDevice deviceA;
    sparrow::test::FakeDevice deviceB;
    auto cmd = deviceA.CreateCommandList().Value();
    cmd->Reset();
    cmd->Begin();
    cmd->End();
    auto foreign = deviceB.CreateBinarySemaphore().Value();
    auto queue = deviceA.CreateQueue();
    sparrow::rhi::QueueSubmitDesc desc;
    desc.commandLists = {cmd.get()};
    desc.waitSemaphores = {foreign.get()};
    auto r = queue->Submit(desc);
    SP_CHECK(!r && r.ErrorValue().code == sparrow::ErrorCode::InvalidHandle);
}

SP_TEST(submit_marks_pending_until_fence_completes) {
    sparrow::test::FakeDevice device;
    auto cmd = device.CreateCommandList().Value();
    cmd->Reset();
    cmd->Begin();
    cmd->End();
    auto queue = device.CreateQueue();
    auto fence = device.CreateFence().Value();
    sparrow::rhi::QueueSubmitDesc desc;
    desc.commandLists = {cmd.get()};
    desc.completionFence = fence.get();
    SP_CHECK(queue->Submit(desc));
    SP_CHECK(cmd->State() == sparrow::rhi::CommandListState::Pending);
    SP_CHECK(!cmd->Reset());
    static_cast<sparrow::test::FakeFence*>(fence.get())->Signal();
    SP_CHECK(fence->Wait(1000) == sparrow::rhi::FenceWaitStatus::Success);
    SP_CHECK(cmd->Reset());
}
