#pragma once
// mystl::stack —— 顺序栈，底层使用自编 vector。
#include <cstddef>
#include "vector.h"

namespace mystl {

template <class T>
class stack {
    vector<T> data_;
public:
    stack() = default;
    explicit stack(std::size_t n) : data_(n) {}

    bool empty() const noexcept { return data_.empty(); }
    std::size_t size() const noexcept { return data_.size(); }

    void push(const T& value) { data_.push_back(value); }
    void push(T&& value) { data_.push_back(std::move(value)); }

    template <class... Args>
    void emplace(Args&&... args) { data_.emplace_back(std::forward<Args>(args)...); }

    void pop() {
        if (!data_.empty()) data_.pop_back();
    }

    T& top() { return data_.back(); }
    const T& top() const { return data_.back(); }

    void clear() noexcept { data_.clear(); }
};

} // namespace mystl
