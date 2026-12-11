#pragma once

#include <Sparrow/Foundation/Error.h>

#include <exception>
#include <utility>
#include <variant>

namespace sparrow {

namespace detail {
template <typename T>
struct ResultSuccessType {
    using type = T;
};

template <>
struct ResultSuccessType<void> {
    using type = std::monostate;
};
}  // namespace detail

template <typename T>
class Result {
public:
    using ValueT = typename detail::ResultSuccessType<T>::type;

    Result() = default;

    Result(ValueT value) : storage_(std::move(value)) {}
    Result(Error error) : storage_(std::move(error)) {}

    explicit operator bool() const {
        return std::holds_alternative<ValueT>(storage_);
    }

    ValueT& Value() & {
        EnsureSuccess();
        return std::get<ValueT>(storage_);
    }

    const ValueT& Value() const& {
        EnsureSuccess();
        return std::get<ValueT>(storage_);
    }

    ValueT&& Value() && {
        EnsureSuccess();
        return std::get<ValueT>(std::move(storage_));
    }

    Error& ErrorValue() & {
        EnsureError();
        return std::get<Error>(storage_);
    }

    const Error& ErrorValue() const& {
        EnsureError();
        return std::get<Error>(storage_);
    }

private:
    void EnsureSuccess() const {
        if (!std::holds_alternative<ValueT>(storage_)) {
            std::terminate();
        }
    }

    void EnsureError() const {
        if (!std::holds_alternative<Error>(storage_)) {
            std::terminate();
        }
    }

    std::variant<ValueT, Error> storage_;
};

}  // namespace sparrow
