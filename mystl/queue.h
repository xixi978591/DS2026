#pragma once
// mystl::queue —— 链式队列，底层使用自编 list。
#include <cstddef>
#include "list.h"

namespace mystl {

template <class T, class Container = list<T>>
class queue {
    Container data_;
public:
    queue() = default;

    bool empty() const noexcept { return data_.empty(); }
    std::size_t size() const noexcept { return data_.size(); }

    void push(const T& value) { data_.push_back(value); }
    void push(T&& value) { data_.push_back(std::move(value)); }

    void pop() {
        if (!data_.empty()) data_.pop_front();
    }

    T& front() { return data_.front(); }
    const T& front() const { return data_.front(); }
    T& back() { return data_.back(); }
    const T& back() const { return data_.back(); }

    void clear() { data_.clear(); }
};

} // namespace mystl
