#include "FakeDevice.h"

#include "FakeBackend.h"

namespace sparrow::test {

FakeDevice::FakeDevice() : ownerId_(NextOwnerId()) {}

FakeDevice::FakeDevice(FakeBackend& backend) : backend_(&backend), ownerId_(NextOwnerId()) {}

FakeDevice::~FakeDevice() {
    if (backend_ != nullptr) {
        backend_->RecordEvent("DestroyDevice");
        backend_->OnObjectDestroyed();
    }
}

}  // namespace sparrow::test
