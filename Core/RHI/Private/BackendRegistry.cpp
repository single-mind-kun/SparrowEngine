#include <Sparrow/RHI/BackendRegistry.h>

#include <cstddef>

namespace sparrow::rhi {

sparrow::Result<void> BackendRegistry::Register(GraphicsBackend backend, BackendFactory factory) {
    const auto index = static_cast<std::size_t>(backend);
    if (factory == nullptr) {
        return sparrow::Error{sparrow::ErrorCode::InvalidArgument, "backend factory must not be null"}.WithContext("BackendRegistry::Register");
    }
    if (factories_[index] != nullptr) {
        return sparrow::Error{sparrow::ErrorCode::InvalidState, "backend already registered"}.WithContext("BackendRegistry::Register");
    }
    factories_[index] = factory;
    return {};
}

sparrow::Result<std::unique_ptr<IBackend>> BackendRegistry::Create(const BackendCreateDesc& desc) {
    const auto index = static_cast<std::size_t>(desc.backend);
    const auto factory = factories_[index];
    if (factory == nullptr) {
        return sparrow::Error{sparrow::ErrorCode::UnsupportedBackend, "backend not registered"}.WithContext("BackendRegistry::Create");
    }
    return factory(desc);
}

}  // namespace sparrow::rhi
