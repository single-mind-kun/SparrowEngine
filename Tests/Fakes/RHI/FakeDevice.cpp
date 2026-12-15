#include "FakeDevice.h"

#include "FakeBackend.h"

namespace sparrow::test {

FakeDevice::FakeDevice(FakeBackend& backend) : backend_(&backend) {}

FakeDevice::~FakeDevice() {
    if (backend_ != nullptr) {
        backend_->RecordEvent("DestroyDevice");
        backend_->OnObjectDestroyed();
    }
}

}  // namespace sparrow::test
