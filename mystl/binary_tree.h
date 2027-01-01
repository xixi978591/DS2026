#pragma once
// mystl::binary_tree —— 链式二叉树，支持叶子构造与两树合并（Huffman 建树用）。
#include <cstddef>
#include <utility>
#include <stdexcept>

namespace mystl {

template <class T>
class binary_tree {
public:
    struct node {
        T value;
        node* left;
        node* right;
        explicit node(const T& v) : value(v), left(nullptr), right(nullptr) {}
        explicit node(T&& v) : value(std::move(v)), left(nullptr), right(nullptr) {}
    };

private:
    node* root_ = nullptr;

    static void destroy(node* x) {
        if (!x) return;
        destroy(x->left);
        destroy(x->right);
        delete x;
    }

    static std::size_t count_nodes(const node* x) {
        return x ? 1 + count_nodes(x->left) + count_nodes(x->right) : 0;
    }

    static int calc_height(const node* x) {
        if (!x) return 0;
        int l = calc_height(x->left);
        int r = calc_height(x->right);
        return 1 + (l > r ? l : r);
    }

    static std::size_t count_leaves(const node* x) {
        if (!x) return 0;
        if (!x->left && !x->right) return 1;
        return count_leaves(x->left) + count_leaves(x->right);
    }

    template <class F>
    static void preorder_impl(const node* x, F& f) {
        if (!x) return;
        f(x);
        preorder_impl(x->left, f);
        preorder_impl(x->right, f);
    }

    template <class F>
    static void inorder_impl(const node* x, F& f) {
        if (!x) return;
        inorder_impl(x->left, f);
        f(x);
        inorder_impl(x->right, f);
    }

    template <class F>
    static void postorder_impl(const node* x, F& f) {
        if (!x) return;
        postorder_impl(x->left, f);
        postorder_impl(x->right, f);
        f(x);
    }

public:
    binary_tree() = default;
    explicit binary_tree(const T& v) : root_(new node(v)) {}
    explicit binary_tree(T&& v) : root_(new node(std::move(v))) {}

    binary_tree(const binary_tree&) = delete;
    binary_tree& operator=(const binary_tree&) = delete;

    binary_tree(binary_tree&& other) noexcept : root_(other.root_) { other.root_ = nullptr; }
    binary_tree& operator=(binary_tree&& other) noexcept {
        if (this != &other) {
            clear();
            root_ = other.root_;
            other.root_ = nullptr;
        }
        return *this;
    }

    ~binary_tree() { clear(); }

    // 接管左右两棵树和新的根值，返回合并后的树。
    static binary_tree join(binary_tree&& left, binary_tree&& right, const T& value) {
        binary_tree t;
        t.root_ = new node(value);
        t.root_->left = left.root_;
        t.root_->right = right.root_;
        left.root_ = nullptr;
        right.root_ = nullptr;
        return t;
    }

    void clear() {
        destroy(root_);
        root_ = nullptr;
    }

    bool empty() const noexcept { return root_ == nullptr; }
    node* root() noexcept { return root_; }
    const node* root() const noexcept { return root_; }

    std::size_t size() const { return count_nodes(root_); }
    int height() const { return calc_height(root_); }
    std::size_t leaf_count() const { return count_leaves(root_); }

    template <class F>
    void preorder(F f) const {
        preorder_impl(root_, f);
    }
    template <class F>
    void inorder(F f) const {
        inorder_impl(root_, f);
    }
    template <class F>
    void postorder(F f) const {
        postorder_impl(root_, f);
    }
};

} // namespace mystl
