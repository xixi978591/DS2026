#pragma once
// mystl::rb_tree —— 红黑树（CLRS 风格，带 NIL 哨兵），支持插入、删除、查找与不变量校验。
#include <cstddef>
#include <functional>
#include <utility>

namespace mystl {

template <class Key, class Compare = std::less<Key>>
class rb_tree {
    struct node {
        Key key;
        bool red;
        node* left;
        node* right;
        node* parent;
        explicit node(const Key& k) : key(k), red(true), left(nullptr), right(nullptr), parent(nullptr) {}
    };

    node nil_;
    node* root_;
    std::size_t size_ = 0;
    Compare comp_;

    node* nil() noexcept { return &nil_; }
    const node* nil() const noexcept { return &nil_; }

    void left_rotate(node* x) {
        node* y = x->right;
        x->right = y->left;
        if (y->left != nil()) y->left->parent = x;
        y->parent = x->parent;
        if (x->parent == nil()) root_ = y;
        else if (x == x->parent->left) x->parent->left = y;
        else x->parent->right = y;
        y->left = x;
        x->parent = y;
    }

    void right_rotate(node* y) {
        node* x = y->left;
        y->left = x->right;
        if (x->right != nil()) x->right->parent = y;
        x->parent = y->parent;
        if (y->parent == nil()) root_ = x;
        else if (y == y->parent->right) y->parent->right = x;
        else y->parent->left = x;
        x->right = y;
        y->parent = x;
    }

    void insert_fixup(node* z) {
        while (z->parent->red) {
            if (z->parent == z->parent->parent->left) {
                node* y = z->parent->parent->right;
                if (y->red) {
                    z->parent->red = false;
                    y->red = false;
                    z->parent->parent->red = true;
                    z = z->parent->parent;
                } else {
                    if (z == z->parent->right) {
                        z = z->parent;
                        left_rotate(z);
                    }
                    z->parent->red = false;
                    z->parent->parent->red = true;
                    right_rotate(z->parent->parent);
                }
            } else {
                node* y = z->parent->parent->left;
                if (y->red) {
                    z->parent->red = false;
                    y->red = false;
                    z->parent->parent->red = true;
                    z = z->parent->parent;
                } else {
                    if (z == z->parent->left) {
                        z = z->parent;
                        right_rotate(z);
                    }
                    z->parent->red = false;
                    z->parent->parent->red = true;
                    left_rotate(z->parent->parent);
                }
            }
        }
        root_->red = false;
    }

    void transplant(node* u, node* v) {
        if (u->parent == nil()) root_ = v;
        else if (u == u->parent->left) u->parent->left = v;
        else u->parent->right = v;
        v->parent = u->parent;
    }

    node* minimum(node* x) const {
        while (x->left != nil()) x = x->left;
        return x;
    }

    void erase_fixup(node* x) {
        while (x != root_ && !x->red) {
            if (x == x->parent->left) {
                node* w = x->parent->right;
                if (w->red) {
                    w->red = false;
                    x->parent->red = true;
                    left_rotate(x->parent);
                    w = x->parent->right;
                }
                if (!w->left->red && !w->right->red) {
                    w->red = true;
                    x = x->parent;
                } else {
                    if (!w->right->red) {
                        w->left->red = false;
                        w->red = true;
                        right_rotate(w);
                        w = x->parent->right;
                    }
                    w->red = x->parent->red;
                    x->parent->red = false;
                    w->right->red = false;
                    left_rotate(x->parent);
                    x = root_;
                }
            } else {
                node* w = x->parent->left;
                if (w->red) {
                    w->red = false;
                    x->parent->red = true;
                    right_rotate(x->parent);
                    w = x->parent->left;
                }
                if (!w->right->red && !w->left->red) {
                    w->red = true;
                    x = x->parent;
                } else {
                    if (!w->left->red) {
                        w->right->red = false;
                        w->red = true;
                        left_rotate(w);
                        w = x->parent->left;
                    }
                    w->red = x->parent->red;
                    x->parent->red = false;
                    w->left->red = false;
                    right_rotate(x->parent);
                    x = root_;
                }
            }
        }
        x->red = false;
    }

    node* find_node(const Key& key) const {
        const node* cur = root_;
        while (cur != nil()) {
            if (comp_(key, cur->key)) cur = cur->left;
            else if (comp_(cur->key, key)) cur = cur->right;
            else return const_cast<node*>(cur);
        }
        return const_cast<node*>(nil());
    }

    static void destroy(node* x, node* nilp) {
        if (x == nilp) return;
        destroy(x->left, nilp);
        destroy(x->right, nilp);
        delete x;
    }

    static int check_black(const node* x, const node* nilp) {
        if (x == nilp) return 1;
        if (x->red && (x->left->red || x->right->red)) return -1;
        int l = check_black(x->left, nilp);
        if (l < 0) return -1;
        int r = check_black(x->right, nilp);
        if (r < 0 || l != r) return -1;
        return l + (x->red ? 0 : 1);
    }

    static bool check_order(const node* x, const node* nilp, const Key* lo, const Key* hi,
                            const Compare& comp) {
        if (x == nilp) return true;
        if (lo && comp(x->key, *lo)) return false;
        if (hi && comp(*hi, x->key)) return false;
        return check_order(x->left, nilp, lo, &x->key, comp) &&
               check_order(x->right, nilp, &x->key, hi, comp);
    }

    template <class F>
    static void inorder_impl(const node* x, const node* nilp, F& f) {
        if (x == nilp) return;
        inorder_impl(x->left, nilp, f);
        f(x->key);
        inorder_impl(x->right, nilp, f);
    }

public:
    explicit rb_tree(const Compare& comp = Compare())
        : nil_(Key()), root_(&nil_), comp_(comp) {
        nil_.red = false;
        nil_.left = nil_.right = nil_.parent = &nil_;
    }

    rb_tree(const rb_tree&) = delete;
    rb_tree& operator=(const rb_tree&) = delete;

    ~rb_tree() { clear(); }

    bool empty() const noexcept { return size_ == 0; }
    std::size_t size() const noexcept { return size_; }

    void clear() {
        destroy(root_, &nil_);
        root_ = &nil_;
        size_ = 0;
        nil_.parent = &nil_;
    }

    bool insert(const Key& key) {
        node* z = new node(key);
        z->left = z->right = z->parent = nil();
        node* y = nil();
        node* x = root_;
        while (x != nil()) {
            y = x;
            if (comp_(z->key, x->key)) x = x->left;
            else if (comp_(x->key, z->key)) x = x->right;
            else {
                delete z;
                return false;
            }
        }
        z->parent = y;
        if (y == nil()) root_ = z;
        else if (comp_(z->key, y->key)) y->left = z;
        else y->right = z;
        insert_fixup(z);
        ++size_;
        return true;
    }

    bool contains(const Key& key) const { return find_node(key) != nil(); }

    bool erase(const Key& key) {
        node* z = find_node(key);
        if (z == nil()) return false;
        node* y = z;
        bool y_orig_red = y->red;
        node* x;
        if (z->left == nil()) {
            x = z->right;
            transplant(z, z->right);
        } else if (z->right == nil()) {
            x = z->left;
            transplant(z, z->left);
        } else {
            y = minimum(z->right);
            y_orig_red = y->red;
            x = y->right;
            if (y->parent == z) {
                x->parent = y;
            } else {
                transplant(y, y->right);
                y->right = z->right;
                y->right->parent = y;
            }
            transplant(z, y);
            y->left = z->left;
            y->left->parent = y;
            y->red = z->red;
        }
        delete z;
        if (!y_orig_red) erase_fixup(x);
        --size_;
        return true;
    }

    // 检查：根为黑、无红红相邻、各路径黑高一致、BST 有序
    bool validate() const {
        if (root_ == nil()) return size_ == 0;
        if (root_->red) return false;
        if (check_black(root_, nil()) < 0) return false;
        return check_order(root_, nil(), nullptr, nullptr, comp_);
    }

    template <class F>
    void inorder(F f) const { inorder_impl(root_, nil(), f); }
};

} // namespace mystl
