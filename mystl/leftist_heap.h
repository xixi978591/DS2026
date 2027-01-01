#pragma once
// mystl::leftist_heap —— 左式堆（可合并堆）。
// Compare(a, b) == true 表示 a 的优先级高于 b；默认 std::less 即小顶堆。
#include <cstddef>
#include <utility>
#include <functional>

namespace mystl {

template <class T, class Compare = std::less<T>>
class leftist_heap {
    struct node {
        T value;
        int npl;          // null path length
        node* left;
        node* right;
        explicit node(const T& v) : value(v), npl(1), left(nullptr), right(nullptr) {}
        explicit node(T&& v) : value(std::move(v)), npl(1), left(nullptr), right(nullptr) {}
    };

    node* root_ = nullptr;
    std::size_t size_ = 0;
    Compare comp_;

    static int npl(const node* x) { return x ? x->npl : 0; }

    static void destroy(node* x) {
        if (!x) return;
        destroy(x->left);
        destroy(x->right);
        delete x;
    }

    node* merge_nodes(node* a, node* b) {
        if (!a) return b;
        if (!b) return a;
        if (comp_(b->value, a->value)) std::swap(a, b);
        a->right = merge_nodes(a->right, b);
        if (npl(a->left) < npl(a->right)) std::swap(a->left, a->right);
        a->npl = npl(a->right) + 1;
        return a;
    }

public:
    explicit leftist_heap(const Compare& comp = Compare()) : comp_(comp) {}
    leftist_heap(const leftist_heap&) = delete;
    leftist_heap& operator=(const leftist_heap&) = delete;

    leftist_heap(leftist_heap&& other) noexcept
        : root_(other.root_), size_(other.size_), comp_(other.comp_) {
        other.root_ = nullptr;
        other.size_ = 0;
    }

    leftist_heap& operator=(leftist_heap&& other) noexcept {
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

    ~leftist_heap() { clear(); }

    bool empty() const noexcept { return root_ == nullptr; }
    std::size_t size() const noexcept { return size_; }
    const T& top() const { return root_->value; }
    T& top() { return root_->value; }

    void clear() {
        destroy(root_);
        root_ = nullptr;
        size_ = 0;
    }

    void push(const T& value) {
        root_ = merge_nodes(root_, new node(value));
        ++size_;
    }

    void push(T&& value) {
        root_ = merge_nodes(root_, new node(std::move(value)));
        ++size_;
    }

    void pop() {
        if (!root_) return;
        node* old = root_;
        root_ = merge_nodes(root_->left, root_->right);
        delete old;
        --size_;
    }

    // 将另一个堆合并进当前堆（另一个堆被清空）。
    void merge(leftist_heap& other) {
        root_ = merge_nodes(root_, other.root_);
        size_ += other.size_;
        other.root_ = nullptr;
        other.size_ = 0;
    }
};

} // namespace mystl
