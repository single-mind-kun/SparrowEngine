#pragma once

#include <cstdint>

namespace sparrow::rhi {

// 强类型资源句柄：0 表示无效；可移动不可复制，移动后源句柄清零。
template <typename Tag>
class Handle {
public:
    Handle() = default;
    explicit Handle(std::uint64_t value) : value_(value) {}

    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;

    Handle(Handle&& other) noexcept : value_(other.value_) {
        other.value_ = 0;
    }

    Handle& operator=(Handle&& other) noexcept {
        if (this != &other) {
            value_ = other.value_;
            other.value_ = 0;
        }
        return *this;
    }

    bool IsValid() const { return value_ != 0; }
    std::uint64_t Value() const { return value_; }

    friend bool operator==(const Handle& a, const Handle& b) { return a.value_ == b.value_; }
    friend bool operator!=(const Handle& a, const Handle& b) { return !(a == b); }

private:
    std::uint64_t value_ = 0;
};

}  // namespace sparrow::rhi
