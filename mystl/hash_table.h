#pragma once
// mystl::hash_table —— 拉链法散列表，桶内使用自编 list，装载因子超阈值时再散列。
#include <cstddef>
#include <functional>
#include <utility>
#include "vector.h"
#include "list.h"

namespace mystl {

template <class Key, class Value, class Hash = std::hash<Key>, class Equal = std::equal_to<Key>>
class hash_table {
    struct entry {
        Key key;
        Value value;
        entry() : key(), value() {}
        entry(const Key& k, const Value& v) : key(k), value(v) {}
    };

    vector<list<entry>> buckets_;
    std::size_t size_ = 0;
    Hash hash_;
    Equal equal_;

    std::size_t bucket_of(const Key& key) const {
        return static_cast<std::size_t>(hash_(key)) % buckets_.size();
    }

    void rehash(std::size_t new_count) {
        if (new_count < 8) new_count = 8;
        vector<list<entry>> fresh(new_count);
        for (std::size_t i = 0; i < buckets_.size(); ++i) {
            for (auto it = buckets_[i].begin(); it != buckets_[i].end(); ++it) {
                std::size_t idx = static_cast<std::size_t>(hash_(it->key)) % new_count;
                fresh[idx].push_back(*it);
            }
        }
        buckets_.swap(fresh);
    }

public:
    explicit hash_table(std::size_t initial_buckets = 16)
        : buckets_(initial_buckets < 8 ? 8 : initial_buckets) {}

    std::size_t size() const noexcept { return size_; }
    bool empty() const noexcept { return size_ == 0; }
    std::size_t bucket_count() const noexcept { return buckets_.size(); }
    double load_factor() const noexcept {
        return buckets_.empty() ? 0.0 : static_cast<double>(size_) / buckets_.size();
    }

    void clear() {
        for (std::size_t i = 0; i < buckets_.size(); ++i) buckets_[i].clear();
        size_ = 0;
    }

    bool insert(const Key& key, const Value& value) {
        if (size_ + 1 > buckets_.size()) rehash(buckets_.size() * 2);
        std::size_t idx = bucket_of(key);
        for (auto it = buckets_[idx].begin(); it != buckets_[idx].end(); ++it) {
            if (equal_(it->key, key)) return false;
        }
        buckets_[idx].push_back(entry(key, value));
        ++size_;
        return true;
    }

    bool find(const Key& key, Value& out) const {
        std::size_t idx = bucket_of(key);
        const list<entry>& chain = buckets_[idx];
        for (auto it = chain.begin(); it != chain.end(); ++it) {
            if (equal_(it->key, key)) {
                out = it->value;
                return true;
            }
        }
        return false;
    }

    bool contains(const Key& key) const {
        std::size_t idx = bucket_of(key);
        const list<entry>& chain = buckets_[idx];
        for (auto it = chain.begin(); it != chain.end(); ++it)
            if (equal_(it->key, key)) return true;
        return false;
    }

    bool erase(const Key& key) {
        std::size_t idx = bucket_of(key);
        list<entry>& chain = buckets_[idx];
        for (auto it = chain.begin(); it != chain.end(); ++it) {
            if (equal_(it->key, key)) {
                chain.erase(it);
                --size_;
                return true;
            }
        }
        return false;
    }

    Value& operator[](const Key& key) {
        if (size_ + 1 > buckets_.size()) rehash(buckets_.size() * 2);
        std::size_t idx = bucket_of(key);
        list<entry>& chain = buckets_[idx];
        for (auto it = chain.begin(); it != chain.end(); ++it)
            if (equal_(it->key, key)) return it->value;
        chain.push_back(entry(key, Value()));
        ++size_;
        return chain.back().value;
    }
};

} // namespace mystl
