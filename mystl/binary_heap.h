#pragma once
// mystl::binary_heap / priority_queue —— 完全二叉堆（默认小顶堆）与优先级队列适配器。
// Compare(a, b) == true 表示 a 的优先级高于 b；默认 std::less 即键值越小优先级越高。
#include <cstddef>
#include <utility>
#include <functional>
#include "vector.h"

namespace mystl {

template <class T, class Compare = std::less<T>>
class binary_heap {
    vector<T> data_;
    Compare comp_;

    void sift_up(std::size_t i) {
        while (i > 0) {
            std::size_t p = (i - 1) / 2;
            if (comp_(data_[i], data_[p])) {
                std::swap(data_[i], data_[p]);
                i = p;
            } else {
                break;
            }
        }
    }

    void sift_down(std::size_t i) {
        std::size_t n = data_.size();
        for (;;) {
            std::size_t l = i * 2 + 1;
            std::size_t r = l + 1;
            std::size_t best = i;
            if (l < n && comp_(data_[l], data_[best])) best = l;
            if (r < n && comp_(data_[r], data_[best])) best = r;
            if (best == i) break;
            std::swap(data_[i], data_[best]);
            i = best;
        }
    }

public:
    explicit binary_heap(const Compare& comp = Compare()) : comp_(comp) {}

    bool empty() const noexcept { return data_.empty(); }
    std::size_t size() const noexcept { return data_.size(); }
    const T& top() const { return data_.front(); }
    T& top() { return data_.front(); }
    void reserve(std::size_t n) { data_.reserve(n); }
    void clear() { data_.clear(); }

    void push(const T& value) {
        data_.push_back(value);
        sift_up(data_.size() - 1);
    }

    void push(T&& value) {
        data_.push_back(std::move(value));
        sift_up(data_.size() - 1);
    }

    // 弹出堆顶并返回（按值移出）。
    T pop() {
        T result = std::move(data_[0]);
        if (data_.size() == 1) {
            data_.pop_back();
        } else {
            data_[0] = std::move(data_.back());
            data_.pop_back();
            sift_down(0);
        }
        return result;
    }

    // 自底向上建堆：O(n)
    void build_heap() {
        for (std::size_t i = data_.size() / 2; i > 0; --i) sift_down(i - 1);
    }
};

template <class T, class Compare = std::less<T>>
class priority_queue {
    binary_heap<T, Compare> heap_;
public:
    explicit priority_queue(const Compare& comp = Compare()) : heap_(comp) {}

    bool empty() const noexcept { return heap_.empty(); }
    std::size_t size() const noexcept { return heap_.size(); }
    const T& top() const { return heap_.top(); }
    T& top() { return heap_.top(); }
    void clear() { heap_.clear(); }

    void push(const T& value) { heap_.push(value); }
    void push(T&& value) { heap_.push(std::move(value)); }

    void pop() { (void)heap_.pop(); }

    T pop_top() { return heap_.pop(); }
};

} // namespace mystl
