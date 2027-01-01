#pragma once
// mystl::bst —— 二叉搜索树（不保证平衡，作为后续平衡树的对照）。
#include <cstddef>
#include <functional>
#include <utility>
#include "vector.h"

namespace mystl {

template <class Key, class Compare = std::less<Key>>
class bst {
    struct node {
        Key key;
        node* left;
        node* right;
        explicit node(const Key& k) : key(k), left(nullptr), right(nullptr) {}
    };

    node* root_ = nullptr;
    std::size_t size_ = 0;
    Compare comp_;

    static void destroy(node* x) {
        if (!x) return;
        destroy(x->left);
        destroy(x->right);
        delete x;
    }

    node* insert_node(node* x, const Key& key, bool& inserted) {
        if (!x) {
            inserted = true;
            return new node(key);
        }
        if (comp_(key, x->key)) x->left = insert_node(x->left, key, inserted);
        else if (comp_(x->key, key)) x->right = insert_node(x->right, key, inserted);
        return x;
    }

    static node* min_node(node* x) {
        while (x && x->left) x = x->left;
        return x;
    }

    node* erase_node(node* x, const Key& key, bool& removed) {
        if (!x) return nullptr;
        if (comp_(key, x->key)) {
            x->left = erase_node(x->left, key, removed);
            return x;
        }
        if (comp_(x->key, key)) {
            x->right = erase_node(x->right, key, removed);
            return x;
        }
        removed = true;
        if (!x->left) {
            node* r = x->right;
            delete x;
            return r;
        }
        if (!x->right) {
            node* l = x->left;
            delete x;
            return l;
        }
        node* succ = min_node(x->right);
        x->key = succ->key;
        bool dummy = false;
        x->right = erase_node(x->right, succ->key, dummy);
        return x;
    }

    static int calc_height(const node* x) {
        if (!x) return 0;
        int l = calc_height(x->left);
        int r = calc_height(x->right);
        return 1 + (l > r ? l : r);
    }

    template <class F>
    static void inorder_impl(const node* x, F& f) {
        if (!x) return;
        inorder_impl(x->left, f);
        f(x->key);
        inorder_impl(x->right, f);
    }

    template <class F>
    static void preorder_impl(const node* x, F& f) {
        if (!x) return;
        f(x->key);
        preorder_impl(x->left, f);
        preorder_impl(x->right, f);
    }

public:
    explicit bst(const Compare& comp = Compare()) : comp_(comp) {}
    bst(const bst&) = delete;
    bst& operator=(const bst&) = delete;

    bst(bst&& other) noexcept : root_(other.root_), size_(other.size_), comp_(other.comp_) {
        other.root_ = nullptr;
        other.size_ = 0;
    }
    bst& operator=(bst&& other) noexcept {
        if (this != &other) {
            clear();
            root_ = other.root_;
            size_ = other.size_;
            comp_ = other.comp_;
            other.root_ = nullptr;
            other.size_ = 0;
        }
        return *this;
    }

    ~bst() { clear(); }

    bool empty() const noexcept { return size_ == 0; }
    std::size_t size() const noexcept { return size_; }
    int height() const { return calc_height(root_); }

    void clear() {
        destroy(root_);
        root_ = nullptr;
        size_ = 0;
    }

    bool insert(const Key& key) {
        bool inserted = false;
        root_ = insert_node(root_, key, inserted);
        if (inserted) ++size_;
        return inserted;
    }

    bool contains(const Key& key) const {
        const node* x = root_;
        while (x) {
            if (comp_(key, x->key)) x = x->left;
            else if (comp_(x->key, key)) x = x->right;
            else return true;
        }
        return false;
    }

    bool erase(const Key& key) {
        bool removed = false;
        root_ = erase_node(root_, key, removed);
        if (removed) --size_;
        return removed;
    }

    bool min(Key& out) const {
        if (!root_) return false;
        const node* x = root_;
        while (x->left) x = x->left;
        out = x->key;
        return true;
    }

    bool max(Key& out) const {
        if (!root_) return false;
        const node* x = root_;
        while (x->right) x = x->right;
        out = x->key;
        return true;
    }

    template <class F>
    void inorder(F f) const { inorder_impl(root_, f); }

    template <class F>
    void preorder(F f) const { preorder_impl(root_, f); }

    vector<Key> sorted_keys() const {
        vector<Key> out;
        out.reserve(size_);
        inorder([&](const Key& k) { out.push_back(k); });
        return out;
    }
};

} // namespace mystl
