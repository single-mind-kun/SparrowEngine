#pragma once

#include <string>
#include <utility>

namespace sparrow {

enum class ErrorCode {
    InvalidArgument,
    InvalidState,
    Unsupported,
    UnsupportedBackend,
    NotFound,
    BackendFailure,
    InvalidHandle,
    InvalidNativeHandle,
    NoSuitableDevice,
    OutOfRange,
    ResourceInUse,
    NoCompatibleMemoryType,
    InvalidShaderCode,
    InvalidPipelineDescription,
    InvalidFrameState,
};

struct Error {
    ErrorCode code;
    std::string message;
    std::string context;

    Error WithContext(std::string newContext) const {
        Error copy = *this;
        copy.context = std::move(newContext);
        return copy;
    }
};

}  // namespace sparrow
