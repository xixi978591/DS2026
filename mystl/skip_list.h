#pragma once
// mystl::skip_list —— 跳表：带随机层数的有序链表，支持插入、查找、删除。
#include <cstddef>
#include <cstdint>
#include <functional>
#include <utility>
#include "vector.h"

namespace mystl {

template <class Key, class Compare = std::less<Key>>
class skip_list {
    static constexpr int MAX_LEVEL = 32;

    struct node {
        Key key;
        vector<node*> next;
        node(const Key& k, int lvl) : key(k), next(static_cast<std::size_t>(lvl + 1), nullptr) {}
    };

    node* head_;
    int level_ = 0;
    std::size_t size_ = 0;
    Compare comp_;
    std::uint64_t rng_ = 0x9E3779B97F4A7C15ULL;

    int random_level() {
        std::uint64_t x = rng_;
        x ^= x << 13;
        x ^= x >> 7;
        x ^= x << 17;
        rng_ = x;
        int lvl = 0;
        while (lvl < MAX_LEVEL - 1 && (x & 1ULL)) {
            ++lvl;
            x >>= 1;
        }
        return lvl;
    }

public:
    explicit skip_list(const Compare& comp = Compare())
        : head_(new node(Key(), MAX_LEVEL - 1)), comp_(comp) {}

    skip_list(const skip_list&) = delete;
    skip_list& operator=(const skip_list&) = delete;

    ~skip_list() { clear(); delete head_; }

    bool empty() const noexcept { return size_ == 0; }
    std::size_t size() const noexcept { return size_; }
    int height() const noexcept { return level_ + 1; }

    void clear() {
        node* cur = head_->next[0];
        while (cur) {
            node* nxt = cur->next[0];
            delete cur;
            cur = nxt;
        }
        for (int i = 0; i < MAX_LEVEL; ++i) head_->next[i] = nullptr;
        level_ = 0;
        size_ = 0;
    }

    bool contains(const Key& key) const {
        const node* cur = head_;
        for (int i = level_; i >= 0; --i) {
            while (cur->next[i] && comp_(cur->next[i]->key, key)) cur = cur->next[i];
        }
        cur = cur->next[0];
        return cur && !comp_(key, cur->key) && !comp_(cur->key, key);
    }

    bool insert(const Key& key) {
        node* update[MAX_LEVEL];
        node* cur = head_;
        for (int i = level_; i >= 0; --i) {
            while (cur->next[i] && comp_(cur->next[i]->key, key)) cur = cur->next[i];
            update[i] = cur;
        }
        cur = cur->next[0];
        if (cur && !comp_(key, cur->key) && !comp_(cur->key, key)) return false;

        int lvl = random_level();
        if (lvl > level_) {
            for (int i = level_ + 1; i <= lvl; ++i) update[i] = head_;
            level_ = lvl;
        }
        node* nd = new node(key, lvl);
        for (int i = 0; i <= lvl; ++i) {
            nd->next[i] = update[i]->next[i];
            update[i]->next[i] = nd;
        }
        ++size_;
        return true;
    }

    bool erase(const Key& key) {
        node* update[MAX_LEVEL];
        node* cur = head_;
        for (int i = level_; i >= 0; --i) {
            while (cur->next[i] && comp_(cur->next[i]->key, key)) cur = cur->next[i];
            update[i] = cur;
        }
        node* target = cur->next[0];
        if (!target || comp_(key, target->key) || comp_(target->key, key)) return false;
        for (int i = 0; i <= level_; ++i) {
            if (update[i]->next[i] == target) update[i]->next[i] = target->next[i];
        }
        delete target;
        --size_;
        while (level_ > 0 && head_->next[level_] == nullptr) --level_;
        return true;
    }

    // 检查第 0 层严格有序、各层指针不越界
    bool validate() const {
        std::size_t cnt = 0;
        const node* cur = head_->next[0];
        while (cur) {
            if (cur->next[0] && !comp_(cur->key, cur->next[0]->key)) return false;
            ++cnt;
            cur = cur->next[0];
        }
        if (cnt != size_) return false;
        for (int i = level_; i >= 0; --i) {
            const node* p = head_->next[i];
            while (p) {
                if (static_cast<int>(p->next.size()) <= i) return false;
                if (p->next[i] && !comp_(p->key, p->next[i]->key)) return false;
                p = p->next[i];
            }
        }
        return true;
    }
};

} // namespace mystl
