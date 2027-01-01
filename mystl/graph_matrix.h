#pragma once
// mystl::graph_matrix —— 邻接矩阵表示的无向/有向带权图。
// 约定：权值 0 表示无边；本课程中的道路距离均为正整数。
#include <cstddef>
#include <stdexcept>
#include "vector.h"

namespace mystl {

template <class Weight = int>
class graph_matrix {
    std::size_t n_ = 0;
    vector<Weight> mat_;   // n_ * n_，行优先

public:
    graph_matrix() = default;

    explicit graph_matrix(std::size_t n, Weight none = Weight())
        : n_(n), mat_(n * n, none) {}

    std::size_t size() const noexcept { return n_; }
    bool empty() const noexcept { return n_ == 0; }

    void reset(std::size_t n, Weight none = Weight()) {
        n_ = n;
        mat_.assign(n * n, none);
    }

    void clear() {
        n_ = 0;
        mat_.clear();
    }

    bool valid(std::size_t u, std::size_t v) const noexcept { return u < n_ && v < n_; }

    void add_edge(std::size_t u, std::size_t v, Weight w, bool undirected = true) {
        if (!valid(u, v)) throw std::out_of_range("mystl::graph_matrix::add_edge");
        mat_[u * n_ + v] = w;
        if (undirected) mat_[v * n_ + u] = w;
    }

    void set_directed(std::size_t u, std::size_t v, Weight w) {
        if (!valid(u, v)) throw std::out_of_range("mystl::graph_matrix::set_directed");
        mat_[u * n_ + v] = w;
    }

    bool remove_edge(std::size_t u, std::size_t v, bool undirected = true) {
        if (!valid(u, v)) throw std::out_of_range("mystl::graph_matrix::remove_edge");
        bool existed = mat_[u * n_ + v] != Weight();
        mat_[u * n_ + v] = Weight();
        if (undirected) mat_[v * n_ + u] = Weight();
        return existed;
    }

    bool has_edge(std::size_t u, std::size_t v) const {
        if (!valid(u, v)) throw std::out_of_range("mystl::graph_matrix::has_edge");
        return mat_[u * n_ + v] != Weight();
    }

    Weight weight(std::size_t u, std::size_t v) const {
        if (!valid(u, v)) throw std::out_of_range("mystl::graph_matrix::weight");
        return mat_[u * n_ + v];
    }

    Weight& at(std::size_t u, std::size_t v) {
        if (!valid(u, v)) throw std::out_of_range("mystl::graph_matrix::at");
        return mat_[u * n_ + v];
    }

    const Weight& at(std::size_t u, std::size_t v) const {
        if (!valid(u, v)) throw std::out_of_range("mystl::graph_matrix::at");
        return mat_[u * n_ + v];
    }

    // 遍历 u 的邻接点：f(v, w)。
    template <class F>
    void for_each_neighbor(std::size_t u, F f) const {
        for (std::size_t v = 0; v < n_; ++v) {
            Weight w = mat_[u * n_ + v];
            if (w != Weight()) f(v, w);
        }
    }

    std::size_t undirected_edge_count() const {
        std::size_t directed = 0;
        for (std::size_t u = 0; u < n_; ++u)
            for (std::size_t v = 0; v < n_; ++v)
                if (mat_[u * n_ + v] != Weight()) ++directed;
        return directed / 2;
    }
};

} // namespace mystl
