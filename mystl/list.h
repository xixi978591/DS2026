#pragma once
// mystl::list —— 带头结点的双向链表。
#include <cstddef>
#include <utility>
#include <stdexcept>

namespace mystl {

template <class T>
class list {
    struct node {
        T value;
        node* prev;
        node* next;
        node(const T& v) : value(v), prev(nullptr), next(nullptr) {}
        node(T&& v) : value(std::move(v)), prev(nullptr), next(nullptr) {}
    };

    node* head_;          // 哨兵
    std::size_t size_;

    node* last() const { return head_->prev; }

    static node* merge_sort(node* first);
    static node* merge_nodes(node* a, node* b);

public:
    class iterator {
        friend class list;
        node* p_;
        explicit iterator(node* p) : p_(p) {}
    public:
        iterator() : p_(nullptr) {}
        T& operator*() const { return p_->value; }
        T* operator->() const { return &p_->value; }
        iterator& operator++() { p_ = p_->next; return *this; }
        iterator operator++(int) { iterator t(*this); p_ = p_->next; return t; }
        iterator& operator--() { p_ = p_->prev; return *this; }
        bool operator==(const iterator& o) const { return p_ == o.p_; }
        bool operator!=(const iterator& o) const { return p_ != o.p_; }
    };

    class const_iterator {
        friend class list;
        const node* p_;
        explicit const_iterator(const node* p) : p_(p) {}
    public:
        const_iterator() : p_(nullptr) {}
        const T& operator*() const { return p_->value; }
        const T* operator->() const { return &p_->value; }
        const_iterator& operator++() { p_ = p_->next; return *this; }
        const_iterator operator++(int) { const_iterator t(*this); p_ = p_->next; return t; }
        const_iterator& operator--() { p_ = p_->prev; return *this; }
        bool operator==(const const_iterator& o) const { return p_ == o.p_; }
        bool operator!=(const const_iterator& o) const { return p_ != o.p_; }
    };

    list() : head_(new node(T())), size_(0) {
        head_->prev = head_;
        head_->next = head_;
    }

    explicit list(std::size_t n, const T& value = T()) : list() {
        for (std::size_t i = 0; i < n; ++i) push_back(value);
    }

    list(const list& other) : list() {
        for (const auto& v : other) push_back(v);
    }

    list(list&& other) noexcept : head_(other.head_), size_(other.size_) {
        other.head_ = new node(T());
        other.head_->prev = other.head_;
        other.head_->next = other.head_;
        other.size_ = 0;
    }

    list& operator=(const list& other) {
        if (this != &other) {
            list tmp(other);
            swap(tmp);
        }
        return *this;
    }

    list& operator=(list&& other) noexcept {
        if (this != &other) {
            clear();
            delete head_;
            head_ = other.head_;
            size_ = other.size_;
            other.head_ = new node(T());
            other.head_->prev = other.head_;
            other.head_->next = other.head_;
            other.size_ = 0;
        }
        return *this;
    }

    ~list() {
        clear();
        delete head_;
    }

    std::size_t size() const noexcept { return size_; }
    bool empty() const noexcept { return size_ == 0; }

    iterator begin() { return iterator(head_->next); }
    iterator end() { return iterator(head_); }
    const_iterator begin() const { return const_iterator(head_->next); }
    const_iterator end() const { return const_iterator(head_); }

    T& front() { return head_->next->value; }
    const T& front() const { return head_->next->value; }
    T& back() { return head_->prev->value; }
    const T& back() const { return head_->prev->value; }

    void clear() {
        node* cur = head_->next;
        while (cur != head_) {
            node* nxt = cur->next;
            delete cur;
            cur = nxt;
        }
        head_->next = head_;
        head_->prev = head_;
        size_ = 0;
    }

    void push_back(const T& value) {
        node* n = new node(value);
        n->prev = head_->prev;
        n->next = head_;
        head_->prev->next = n;
        head_->prev = n;
        ++size_;
    }

    void push_back(T&& value) {
        node* n = new node(std::move(value));
        n->prev = head_->prev;
        n->next = head_;
        head_->prev->next = n;
        head_->prev = n;
        ++size_;
    }

    void push_front(const T& value) {
        node* n = new node(value);
        n->prev = head_;
        n->next = head_->next;
        head_->next->prev = n;
        head_->next = n;
        ++size_;
    }

    void pop_back() {
        if (empty()) return;
        node* n = head_->prev;
        n->prev->next = head_;
        head_->prev = n->prev;
        delete n;
        --size_;
    }

    void pop_front() {
        if (empty()) return;
        node* n = head_->next;
        head_->next = n->next;
        n->next->prev = head_;
        delete n;
        --size_;
    }

    iterator insert(iterator pos, const T& value) {
        node* cur = pos.p_;
        node* n = new node(value);
        n->next = cur;
        n->prev = cur->prev;
        cur->prev->next = n;
        cur->prev = n;
        ++size_;
        return iterator(n);
    }

    iterator erase(iterator pos) {
        if (pos.p_ == head_) return end();
        node* n = pos.p_;
        node* nxt = n->next;
        n->prev->next = n->next;
        n->next->prev = n->prev;
        delete n;
        --size_;
        return iterator(nxt);
    }

    iterator erase(iterator first, iterator last) {
        while (first != last) first = erase(first);
        return last;
    }

    void reverse() {
        if (size_ <= 1) return;
        node* cur = head_->next;
        while (cur != head_) {
            node* nxt = cur->next;
            node* tmp = cur->prev;
            cur->prev = cur->next;
            cur->next = tmp;
            cur = nxt;
        }
        // 交换哨兵的 prev / next
        node* tmp = head_->prev;
        head_->prev = head_->next;
        head_->next = tmp;
    }

    // 链表归并排序（稳定）
    void sort() {
        if (size_ <= 1) return;
        node* first = head_->next;
        first->prev = nullptr;
        head_->prev->next = nullptr;
        node* sorted = merge_sort(first);
        head_->next = sorted;
        sorted->prev = head_;
        node* tail = sorted;
        while (tail->next) tail = tail->next;
        tail->next = head_;
        head_->prev = tail;
    }

    void swap(list& other) noexcept {
        node* h = head_; head_ = other.head_; other.head_ = h;
        std::size_t s = size_; size_ = other.size_; other.size_ = s;
    }

    bool operator==(const list& other) const {
        if (size_ != other.size_) return false;
        const_iterator a = begin(), b = other.begin();
        for (; a != end(); ++a, ++b)
            if (!(*a == *b)) return false;
        return true;
    }
};

template <class T>
typename list<T>::node* list<T>::merge_nodes(node* a, node* b) {
    node dummy{T()};
    node* tail = &dummy;
    while (a && b) {
        if (!(b->value < a->value)) {
            tail->next = a;
            a->prev = tail;
            tail = a;
            a = a->next;
        } else {
            tail->next = b;
            b->prev = tail;
            tail = b;
            b = b->next;
        }
    }
    node* rest = a ? a : b;
    tail->next = rest;
    if (rest) rest->prev = tail;
    node* head = dummy.next;
    if (head) head->prev = nullptr;
    return head;
}

template <class T>
typename list<T>::node* list<T>::merge_sort(node* first) {
    if (!first || !first->next) return first;
    node* slow = first;
    node* fast = first->next;
    while (fast && fast->next) {
        slow = slow->next;
        fast = fast->next->next;
    }
    node* mid = slow->next;
    slow->next = nullptr;
    if (mid) mid->prev = nullptr;
    node* left = merge_sort(first);
    node* right = merge_sort(mid);
    return merge_nodes(left, right);
}

} // namespace mystl
