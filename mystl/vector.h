#pragma once
// mystl::vector —— 顺序表（动态数组），手写内存管理与扩容。
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <initializer_list>
#include <new>

namespace mystl {

template <class T>
class vector {
public:
    using value_type = T;
    using size_type = std::size_t;
    using iterator = T*;
    using const_iterator = const T*;

private:
    T* data_ = nullptr;
    size_type size_ = 0;
    size_type cap_ = 0;

    static T* allocate(size_type n) {
        if (n == 0) return nullptr;
        return static_cast<T*>(::operator new(n * sizeof(T)));
    }
    static void deallocate(T* p) { ::operator delete(p); }

    void destroy_all() {
        for (size_type i = 0; i < size_; ++i) data_[i].~T();
    }

    void reallocate(size_type newcap) {
        T* nd = allocate(newcap);
        size_type built = 0;
        try {
            for (; built < size_; ++built)
                ::new (static_cast<void*>(nd + built)) T(std::move_if_noexcept(data_[built]));
        } catch (...) {
            for (size_type j = 0; j < built; ++j) nd[j].~T();
            deallocate(nd);
            throw;
        }
        for (size_type j = 0; j < size_; ++j) data_[j].~T();
        deallocate(data_);
        data_ = nd;
        cap_ = newcap;
    }

public:
    vector() noexcept = default;

    explicit vector(size_type n) : data_(allocate(n)), size_(n), cap_(n) {
        size_type built = 0;
        try {
            for (; built < n; ++built) ::new (static_cast<void*>(data_ + built)) T();
        } catch (...) {
            for (size_type j = 0; j < built; ++j) data_[j].~T();
            deallocate(data_);
            data_ = nullptr; size_ = cap_ = 0;
            throw;
        }
    }

    vector(size_type n, const T& value) : data_(allocate(n)), size_(n), cap_(n) {
        size_type built = 0;
        try {
            for (; built < n; ++built) ::new (static_cast<void*>(data_ + built)) T(value);
        } catch (...) {
            for (size_type j = 0; j < built; ++j) data_[j].~T();
            deallocate(data_);
            data_ = nullptr; size_ = cap_ = 0;
            throw;
        }
    }

    vector(std::initializer_list<T> il) {
        reserve(il.size());
        for (const T& v : il) emplace_back(v);
    }

    vector(const vector& other) {
        reserve(other.size_);
        for (size_type i = 0; i < other.size_; ++i) emplace_back(other.data_[i]);
    }

    vector(vector&& other) noexcept
        : data_(other.data_), size_(other.size_), cap_(other.cap_) {
        other.data_ = nullptr; other.size_ = 0; other.cap_ = 0;
    }

    vector& operator=(const vector& other) {
        if (this != &other) {
            vector tmp(other);
            swap(tmp);
        }
        return *this;
    }

    vector& operator=(vector&& other) noexcept {
        if (this != &other) {
            destroy_all();
            deallocate(data_);
            data_ = other.data_; size_ = other.size_; cap_ = other.cap_;
            other.data_ = nullptr; other.size_ = 0; other.cap_ = 0;
        }
        return *this;
    }

    ~vector() {
        destroy_all();
        deallocate(data_);
    }

    // ---------- 容量 ----------
    size_type size() const noexcept { return size_; }
    size_type capacity() const noexcept { return cap_; }
    bool empty() const noexcept { return size_ == 0; }
    T* data() noexcept { return data_; }
    const T* data() const noexcept { return data_; }

    void reserve(size_type n) {
        if (n > cap_) reallocate(n);
    }

    void resize(size_type n) {
        if (n > size_) {
            if (n > cap_) reallocate(n > cap_ * 2 ? n : (cap_ == 0 ? n : cap_ * 2));
            size_type built = size_;
            try {
                for (; built < n; ++built) ::new (static_cast<void*>(data_ + built)) T();
            } catch (...) {
                for (size_type j = size_; j < built; ++j) data_[j].~T();
                throw;
            }
            size_ = n;
        } else if (n < size_) {
            for (size_type i = n; i < size_; ++i) data_[i].~T();
            size_ = n;
        }
    }

    void clear() noexcept {
        destroy_all();
        size_ = 0;
    }

    // ---------- 元素访问 ----------
    T& operator[](size_type i) { return data_[i]; }
    const T& operator[](size_type i) const { return data_[i]; }

    T& at(size_type i) {
        if (i >= size_) throw std::out_of_range("mystl::vector::at");
        return data_[i];
    }
    const T& at(size_type i) const {
        if (i >= size_) throw std::out_of_range("mystl::vector::at");
        return data_[i];
    }

    T& front() { return data_[0]; }
    const T& front() const { return data_[0]; }
    T& back() { return data_[size_ - 1]; }
    const T& back() const { return data_[size_ - 1]; }

    iterator begin() noexcept { return data_; }
    iterator end() noexcept { return data_ + size_; }
    const_iterator begin() const noexcept { return data_; }
    const_iterator end() const noexcept { return data_ + size_; }
    const_iterator cbegin() const noexcept { return data_; }
    const_iterator cend() const noexcept { return data_ + size_; }

    // ---------- 修改 ----------
    void push_back(const T& value) {
        if (size_ == cap_) reallocate(cap_ == 0 ? 4 : cap_ * 2);
        ::new (static_cast<void*>(data_ + size_)) T(value);
        ++size_;
    }

    void push_back(T&& value) {
        if (size_ == cap_) reallocate(cap_ == 0 ? 4 : cap_ * 2);
        ::new (static_cast<void*>(data_ + size_)) T(std::move(value));
        ++size_;
    }

    template <class... Args>
    T& emplace_back(Args&&... args) {
        if (size_ == cap_) reallocate(cap_ == 0 ? 4 : cap_ * 2);
        T* slot = ::new (static_cast<void*>(data_ + size_)) T(std::forward<Args>(args)...);
        ++size_;
        return *slot;
    }

    void pop_back() {
        --size_;
        data_[size_].~T();
    }

    iterator insert(iterator pos, const T& value) {
        size_type idx = static_cast<size_type>(pos - data_);
        if (idx > size_) throw std::out_of_range("mystl::vector::insert");
        if (size_ == cap_) {
            reallocate(cap_ == 0 ? 4 : cap_ * 2);
        }
        if (idx == size_) {
            ::new (static_cast<void*>(data_ + size_)) T(value);
            ++size_;
        } else {
            ::new (static_cast<void*>(data_ + size_)) T(std::move(data_[size_ - 1]));
            for (size_type i = size_ - 1; i > idx; --i) data_[i] = std::move(data_[i - 1]);
            data_[idx] = value;
            ++size_;
        }
        return data_ + idx;
    }

    iterator insert(iterator pos, T&& value) {
        size_type idx = static_cast<size_type>(pos - data_);
        if (idx > size_) throw std::out_of_range("mystl::vector::insert");
        if (size_ == cap_) reallocate(cap_ == 0 ? 4 : cap_ * 2);
        if (idx == size_) {
            ::new (static_cast<void*>(data_ + size_)) T(std::move(value));
            ++size_;
        } else {
            ::new (static_cast<void*>(data_ + size_)) T(std::move(data_[size_ - 1]));
            for (size_type i = size_ - 1; i > idx; --i) data_[i] = std::move(data_[i - 1]);
            data_[idx] = std::move(value);
            ++size_;
        }
        return data_ + idx;
    }

    iterator erase(iterator pos) {
        size_type idx = static_cast<size_type>(pos - data_);
        if (idx >= size_) throw std::out_of_range("mystl::vector::erase");
        for (size_type i = idx; i + 1 < size_; ++i) data_[i] = std::move(data_[i + 1]);
        --size_;
        data_[size_].~T();
        return data_ + idx;
    }

    iterator erase(iterator first, iterator last) {
        size_type l = static_cast<size_type>(first - data_);
        size_type r = static_cast<size_type>(last - data_);
        if (l > r || r > size_) throw std::out_of_range("mystl::vector::erase");
        size_type n = r - l;
        for (size_type i = r; i < size_; ++i) data_[i - n] = std::move(data_[i]);
        for (size_type i = size_ - n; i < size_; ++i) data_[i].~T();
        size_ -= n;
        return data_ + l;
    }

    void assign(size_type n, const T& value) {
        vector tmp(n, value);
        swap(tmp);
    }

    void swap(vector& other) noexcept {
        T* d = data_; data_ = other.data_; other.data_ = d;
        size_type s = size_; size_ = other.size_; other.size_ = s;
        size_type c = cap_; cap_ = other.cap_; other.cap_ = c;
    }

    bool operator==(const vector& other) const {
        if (size_ != other.size_) return false;
        for (size_type i = 0; i < size_; ++i)
            if (!(data_[i] == other.data_[i])) return false;
        return true;
    }
    bool operator!=(const vector& other) const { return !(*this == other); }
};

} // namespace mystl
