#pragma once
// mystl::bitmap —— 位图，按位存储 0/1，支持动态增长。
#include <cstddef>
#include <stdexcept>
#include <string>
#include "vector.h"

namespace mystl {

class bitmap {
    vector<unsigned char> bytes_;
    std::size_t nbits_ = 0;

    static std::size_t byte_index(std::size_t i) { return i >> 3; }
    static unsigned char bit_mask(std::size_t i) { return static_cast<unsigned char>(1u << (i & 7u)); }

public:
    bitmap() = default;
    explicit bitmap(std::size_t n, bool value = false) { resize(n, value); }

    std::size_t size() const noexcept { return nbits_; }
    bool empty() const noexcept { return nbits_ == 0; }

    void resize(std::size_t n, bool value = false) {
        std::size_t need = (n + 7) / 8;
        if (need > bytes_.size()) bytes_.resize(need);
        if (n < nbits_) {
            // 清掉被截断字节里的高位
            std::size_t cut = n & 7u;
            if (cut != 0 && byte_index(n) < bytes_.size())
                bytes_[byte_index(n)] &= static_cast<unsigned char>((1u << cut) - 1u);
        }
        nbits_ = n;
        if (value) {
            for (std::size_t i = 0; i < nbits_; ++i) set(i);
        }
        if (bytes_.size() > need) bytes_.resize(need);
    }

    void clear() {
        bytes_.clear();
        nbits_ = 0;
    }

    void set(std::size_t i) {
        if (i >= nbits_) resize(i + 1, false);
        bytes_[byte_index(i)] |= bit_mask(i);
    }

    void reset(std::size_t i) {
        if (i >= nbits_) throw std::out_of_range("mystl::bitmap::reset");
        bytes_[byte_index(i)] &= static_cast<unsigned char>(~bit_mask(i));
    }

    void toggle(std::size_t i) {
        if (i >= nbits_) resize(i + 1, false);
        bytes_[byte_index(i)] ^= bit_mask(i);
    }

    bool test(std::size_t i) const {
        if (i >= nbits_) throw std::out_of_range("mystl::bitmap::test");
        return (bytes_[byte_index(i)] & bit_mask(i)) != 0;
    }

    void push_back(bool bit) {
        std::size_t pos = nbits_;
        resize(nbits_ + 1, false);
        if (bit) set(pos);
    }

    std::size_t count() const noexcept {
        std::size_t c = 0;
        for (std::size_t i = 0; i < nbits_; ++i)
            if (test(i)) ++c;
        return c;
    }

    // 以 0/1 字符串返回前 len 位（len 默认全部有效位）。
    std::string to_string(std::size_t len = static_cast<std::size_t>(-1)) const {
        if (len > nbits_) len = nbits_;
        std::string s;
        s.reserve(len);
        for (std::size_t i = 0; i < len; ++i) s.push_back(test(i) ? '1' : '0');
        return s;
    }

    bool operator==(const bitmap& other) const {
        if (nbits_ != other.nbits_) return false;
        for (std::size_t i = 0; i < nbits_; ++i)
            if (test(i) != other.test(i)) return false;
        return true;
    }

    bool operator!=(const bitmap& other) const { return !(*this == other); }
};

} // namespace mystl
