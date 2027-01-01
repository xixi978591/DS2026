#pragma once
// mystl::splay_tree —— 伸展树：每次访问把结点旋转到根，均摊 O(log n)。
#include <cstddef>
#include <functional>
#include <utility>
#include "vector.h"

namespace mystl {

template <class Key, class Compare = std::less<Key>>
class splay_tree {
    struct node {
        Key key;
        node* left;
        node* right;
        node* parent;
        explicit node(const Key& k) : key(k), left(nullptr), right(nullptr), parent(nullptr) {}
    };

    node* root_ = nullptr;
    std::size_t size_ = 0;
    Compare comp_;

    void rotate(node* x) {
        node* p = x->parent;
        node* g = p ? p->parent : nullptr;
        if (p->left == x) {
            p->left = x->right;
            if (x->right) x->right->parent = p;
            x->right = p;
        } else {
            p->right = x->left;
            if (x->left) x->left->parent = p;
            x->left = p;
        }
        p->parent = x;
        x->parent = g;
        if (!g) root_ = x;
        else if (g->left == p) g->left = x;
        else g->right = x;
    }

    void splay(node* x) {
        while (x->parent) {
            node* p = x->parent;
            node* g = p->parent;
            if (!g) {
                rotate(x);
            } else if ((g->left == p) == (p->left == x)) {
                rotate(p);
                rotate(x);
            } else {
                rotate(x);
                rotate(x);
            }
        }
        root_ = x;
    }

    node* find_node(const Key& key) const {
        node* cur = root_;
        while (cur) {
            if (comp_(key, cur->key)) cur = cur->left;
            else if (comp_(cur->key, key)) cur = cur->right;
            else return cur;
        }
        return nullptr;
    }

    static void destroy(node* x) {
        if (!x) return;
        destroy(x->left);
        destroy(x->right);
        delete x;
    }

    static int check_height(const node* x) {
        if (!x) return 0;
        int l = check_height(x->left);
        int r = check_height(x->right);
        if (l < 0 || r < 0) return -1;
        return 1 + (l > r ? l : r);
    }

    static bool check_tree(const node* x, const node* parent, const Key* lo, const Key* hi,
                           const Compare& comp) {
        if (!x) return true;
        if (x->parent != parent) return false;
        if (lo && comp(x->key, *lo)) return false;
        if (hi && comp(*hi, x->key)) return false;
        return check_tree(x->left, x, lo, &x->key, comp) &&
               check_tree(x->right, x, &x->key, hi, comp);
    }

    template <class F>
    static void inorder_impl(const node* x, F& f) {
        if (!x) return;
        inorder_impl(x->left, f);
        f(x->key);
        inorder_impl(x->right, f);
    }

public:
    explicit splay_tree(const Compare& comp = Compare()) : comp_(comp) {}
    splay_tree(const splay_tree&) = delete;
    splay_tree& operator=(const splay_tree&) = delete;

    splay_tree(splay_tree&& other) noexcept : root_(other.root_), size_(other.size_), comp_(other.comp_) {
        other.root_ = nullptr;
        other.size_ = 0;
    }
    splay_tree& operator=(splay_tree&& other) noexcept {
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
    ~splay_tree() { clear(); }

    bool empty() const noexcept { return size_ == 0; }
    std::size_t size() const noexcept { return size_; }

    void clear() {
        destroy(root_);
        root_ = nullptr;
        size_ = 0;
    }

    bool insert(const Key& key) {
        if (!root_) {
            root_ = new node(key);
            size_ = 1;
            return true;
        }
        node* cur = root_;
        node* p = nullptr;
        while (cur) {
            p = cur;
            if (comp_(key, cur->key)) cur = cur->left;
            else if (comp_(cur->key, key)) cur = cur->right;
            else {
                splay(cur);
                return false;
            }
        }
        node* z = new node(key);
        z->parent = p;
        if (comp_(key, p->key)) p->left = z;
        else p->right = z;
        ++size_;
        splay(z);
        return true;
    }

    // 查找并伸展到根
    bool find(const Key& key) {
        node* x = find_node(key);
        if (!x) return false;
        splay(x);
        return true;
    }

    bool contains(const Key& key) const { return find_node(key) != nullptr; }

    bool erase(const Key& key) {
        node* x = find_node(key);
        if (!x) return false;
        splay(x);
        node* l = x->left;
        node* r = x->right;
        if (l) l->parent = nullptr;
        if (r) r->parent = nullptr;
        delete x;
        --size_;
        if (!l) {
            root_ = r;
        } else {
            root_ = l;
            node* m = l;
            while (m->right) m = m->right;
            splay(m);                 // 最大结点伸展到根，此时它没有右孩子
            root_->right = r;
            if (r) r->parent = root_;
        }
        return true;
    }

    // 检查 BST 序、父指针和高度（自检用）
    bool validate() const {
        if (!root_) return size_ == 0;
        if (root_->parent != nullptr) return false;
        if (check_height(root_) < 0) return false;
        // 借助中序序列检查严格递增
        vector<Key> keys;
        keys.reserve(size_);
        inorder([&](const Key& k) { keys.push_back(k); });
        if (keys.size() != size_) return false;
        for (std::size_t i = 1; i < keys.size(); ++i)
            if (!comp_(keys[i - 1], keys[i])) return false;
        return check_tree(root_, nullptr, nullptr, nullptr, comp_);
    }

    template <class F>
    void inorder(F f) const { inorder_impl(root_, f); }
};

} // namespace mystl
