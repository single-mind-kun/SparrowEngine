#pragma once

#include <string>

namespace sparrow {

enum class ErrorCode {
    InvalidArgument,
    InvalidState,
    Unsupported,
    NotFound,
    BackendFailure,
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
