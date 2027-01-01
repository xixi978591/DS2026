#pragma once
// mystl::avl —— AVL 树：带平衡因子的二叉搜索树，支持插入、删除、查找。
#include <cstddef>
#include <functional>
#include <utility>

namespace mystl {

template <class Key, class Compare = std::less<Key>>
class avl {
    struct node {
        Key key;
        int height;
        node* left;
        node* right;
        explicit node(const Key& k) : key(k), height(1), left(nullptr), right(nullptr) {}
    };

    node* root_ = nullptr;
    std::size_t size_ = 0;
    Compare comp_;

    static int h(const node* x) { return x ? x->height : 0; }
    static int bf(const node* x) { return x ? h(x->left) - h(x->right) : 0; }
    static void update(node* x) {
        int l = h(x->left), r = h(x->right);
        x->height = 1 + (l > r ? l : r);
    }

    static node* rotate_right(node* y) {
        node* x = y->left;
        y->left = x->right;
        x->right = y;
        update(y);
        update(x);
        return x;
    }

    static node* rotate_left(node* x) {
        node* y = x->right;
        x->right = y->left;
        y->left = x;
        update(x);
        update(y);
        return y;
    }

    static node* rebalance(node* x) {
        update(x);
        int b = bf(x);
        if (b > 1) {
            if (bf(x->left) < 0) x->left = rotate_left(x->left);
            return rotate_right(x);
        }
        if (b < -1) {
            if (bf(x->right) > 0) x->right = rotate_right(x->right);
            return rotate_left(x);
        }
        return x;
    }

    node* insert_node(node* x, const Key& key, bool& inserted) {
        if (!x) {
            inserted = true;
            return new node(key);
        }
        if (comp_(key, x->key)) x->left = insert_node(x->left, key, inserted);
        else if (comp_(x->key, key)) x->right = insert_node(x->right, key, inserted);
        else return x;
        return rebalance(x);
    }

    static node* min_node(node* x) {
        while (x && x->left) x = x->left;
        return x;
    }

    node* erase_node(node* x, const Key& key, bool& removed) {
        if (!x) return nullptr;
        if (comp_(key, x->key)) {
            x->left = erase_node(x->left, key, removed);
            return rebalance(x);
        }
        if (comp_(x->key, key)) {
            x->right = erase_node(x->right, key, removed);
            return rebalance(x);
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
        return rebalance(x);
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
        if (l < 0 || r < 0 || (l - r > 1) || (r - l > 1)) return -1;
        return 1 + (l > r ? l : r);
    }

    static bool check_order(const node* x, const Key& lo, const Key& hi, bool has_lo, bool has_hi,
                            const Compare& comp) {
        if (!x) return true;
        if (has_lo && comp(x->key, lo)) return false;
        if (has_hi && comp(hi, x->key)) return false;
        return check_order(x->left, lo, x->key, has_lo, true, comp) &&
               check_order(x->right, x->key, hi, true, has_hi, comp);
    }

    template <class F>
    static void inorder_impl(const node* x, F& f) {
        if (!x) return;
        inorder_impl(x->left, f);
        f(x->key);
        inorder_impl(x->right, f);
    }

public:
    explicit avl(const Compare& comp = Compare()) : comp_(comp) {}
    avl(const avl&) = delete;
    avl& operator=(const avl&) = delete;

    avl(avl&& other) noexcept : root_(other.root_), size_(other.size_), comp_(other.comp_) {
        other.root_ = nullptr;
        other.size_ = 0;
    }
    avl& operator=(avl&& other) noexcept {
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
    ~avl() { clear(); }

    bool empty() const noexcept { return size_ == 0; }
    std::size_t size() const noexcept { return size_; }
    int height() const { return h(root_); }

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

    bool erase(const Key& key) {
        bool removed = false;
        root_ = erase_node(root_, key, removed);
        if (removed) --size_;
        return removed;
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

    bool validate() const {
        if (check_height(root_) < 0) return false;
        if (!root_) return true;
        const node* x = root_;
        while (x->left) x = x->left;
        Key lo = x->key;
        x = root_;
        while (x->right) x = x->right;
        Key hi = x->key;
        return check_order(root_, lo, hi, true, true, comp_);
    }

    template <class F>
    void inorder(F f) const { inorder_impl(root_, f); }
};

} // namespace mystl
