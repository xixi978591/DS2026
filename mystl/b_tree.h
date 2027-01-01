#pragma once
// mystl::b_tree —— B 树（最小度数 T，每个结点最多 2T-1 个关键字），支持插入、查找、中序遍历。
#include <cstddef>
#include <functional>
#include <utility>
#include "vector.h"

namespace mystl {

template <class Key, int T = 3, class Compare = std::less<Key>>
class b_tree {
    struct node {
        bool leaf;
        vector<Key> keys;
        vector<node*> children;
        explicit node(bool is_leaf = false) : leaf(is_leaf) {}
    };

    node* root_ = nullptr;
    std::size_t size_ = 0;
    Compare comp_;

    static const int MAX_KEYS = 2 * T - 1;

    node* find_node(const Key& key) const {
        const node* x = root_;
        while (x) {
            int i = 0;
            while (i < static_cast<int>(x->keys.size()) && comp_(x->keys[i], key)) ++i;
            if (i < static_cast<int>(x->keys.size()) && !comp_(key, x->keys[i])) return const_cast<node*>(x);
            if (x->leaf) return nullptr;
            x = x->children[i];
        }
        return nullptr;
    }

    void split_child(node* x, int i) {
        node* y = x->children[i];
        node* z = new node(y->leaf);
        Key mid = y->keys[T - 1];
        for (int j = T; j < MAX_KEYS; ++j) z->keys.push_back(y->keys[j]);
        if (!y->leaf) {
            for (int j = T; j <= MAX_KEYS; ++j) z->children.push_back(y->children[j]);
        }
        y->keys.resize(T - 1);
        if (!y->leaf) y->children.resize(T);
        x->keys.insert(x->keys.begin() + i, mid);
        x->children.insert(x->children.begin() + i + 1, z);
    }

    void insert_nonfull(node* x, const Key& key) {
        int i = static_cast<int>(x->keys.size()) - 1;
        if (x->leaf) {
            x->keys.push_back(key);
            while (i >= 0 && comp_(key, x->keys[i])) {
                x->keys[i + 1] = x->keys[i];
                --i;
            }
            x->keys[i + 1] = key;
        } else {
            while (i >= 0 && comp_(key, x->keys[i])) --i;
            ++i;
            if (x->children[i]->keys.size() == static_cast<std::size_t>(MAX_KEYS)) {
                split_child(x, i);
                if (comp_(x->keys[i], key)) ++i;
            }
            insert_nonfull(x->children[i], key);
        }
    }

    static void destroy(node* x) {
        if (!x) return;
        for (std::size_t i = 0; i < x->children.size(); ++i) destroy(x->children[i]);
        delete x;
    }

    static int check_depth(const node* x) {
        if (x->leaf) return 1;
        int d = check_depth(x->children[0]);
        for (std::size_t i = 1; i < x->children.size(); ++i)
            if (check_depth(x->children[i]) != d) return -1;
        return d + 1;
    }

    bool check_node(const node* x, bool is_root) const {
        if (!x) return false;
        if (static_cast<int>(x->keys.size()) > MAX_KEYS) return false;
        if (!is_root && static_cast<int>(x->keys.size()) < T - 1) return false;
        if (!x->leaf && x->children.size() != x->keys.size() + 1) return false;
        if (x->leaf && !x->children.empty()) return false;
        for (std::size_t i = 1; i < x->keys.size(); ++i)
            if (!comp_(x->keys[i - 1], x->keys[i])) return false;
        for (std::size_t i = 0; i < x->children.size(); ++i)
            if (!check_node(x->children[i], false)) return false;
        return true;
    }

    template <class F>
    static void traverse_impl(const node* x, F& f) {
        for (std::size_t i = 0; i < x->keys.size(); ++i) {
            if (!x->leaf) traverse_impl(x->children[i], f);
            f(x->keys[i]);
        }
        if (!x->leaf) traverse_impl(x->children[x->keys.size()], f);
    }

public:
    explicit b_tree(const Compare& comp = Compare()) : comp_(comp) {}
    b_tree(const b_tree&) = delete;
    b_tree& operator=(const b_tree&) = delete;

    ~b_tree() { clear(); }

    bool empty() const noexcept { return size_ == 0; }
    std::size_t size() const noexcept { return size_; }

    void clear() {
        destroy(root_);
        root_ = nullptr;
        size_ = 0;
    }

    bool contains(const Key& key) const { return find_node(key) != nullptr; }

    bool insert(const Key& key) {
        if (!root_) {
            root_ = new node(true);
            root_->keys.push_back(key);
            size_ = 1;
            return true;
        }
        if (find_node(key)) return false;
        if (root_->keys.size() == static_cast<std::size_t>(MAX_KEYS)) {
            node* s = new node(false);
            s->children.push_back(root_);
            split_child(s, 0);
            root_ = s;
        }
        insert_nonfull(root_, key);
        ++size_;
        return true;
    }

    int height() const {
        int h = 0;
        const node* x = root_;
        while (x) {
            ++h;
            if (x->leaf) break;
            x = x->children[0];
        }
        return h;
    }

    bool validate() const {
        if (!root_) return size_ == 0;
        if (!check_node(root_, true)) return false;
        if (!root_->leaf && root_->keys.empty()) return false;
        return check_depth(root_) > 0;
    }

    template <class F>
    void traverse(F f) const {
        if (root_) traverse_impl(root_, f);
    }
};

} // namespace mystl
