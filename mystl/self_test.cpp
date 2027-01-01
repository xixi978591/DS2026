// mystl 自检程序：逐个验证各数据结构的插入、查找、删除与不变量。
// 编译：g++ -std=c++17 -O2 -I. mystl/self_test.cpp -o build/self_test.exe
#include <iostream>
#include <string>
#include "mystl/mystl.h"

using namespace mystl;

static int failures = 0;

#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            std::cerr << "  [FAIL] " << #cond << " (line " << __LINE__ << ")\n"; \
            ++failures;                                                          \
        }                                                                        \
    } while (0)

static void print_result(const char* name, int before) {
    bool ok = (failures == before);
    std::cout << (ok ? "[PASS] " : "[FAIL] ") << name << "\n";
}

static void test_vector() {
    int f = failures;
    vector<int> v;
    for (int i = 0; i < 10; ++i) v.push_back(i);
    CHECK(v.size() == 10 && v.front() == 0 && v.back() == 9 && v[5] == 5);
    v.insert(v.begin() + 3, 99);
    CHECK(v.size() == 11 && v[3] == 99 && v[4] == 3);
    v.erase(v.begin() + 3);
    CHECK(v.size() == 10 && v[3] == 3);
    vector<int> copy(v);
    CHECK(copy == v);
    vector<int> moved(std::move(copy));
    CHECK(moved.size() == 10 && copy.empty());
    for (int i = 0; i < 10; ++i) moved.pop_back();
    CHECK(moved.empty());
    vector<int> big;
    big.reserve(100);
    for (int i = 0; i < 100; ++i) big.push_back(i);
    CHECK(big.capacity() >= 100 && big[99] == 99);
    big.resize(50);
    CHECK(big.size() == 50);
    std::string names;
    vector<std::string> sv;
    sv.push_back("ds");
    sv.push_back("2026");
    for (const auto& s : sv) names += s;
    CHECK(names == "ds2026");
    print_result("vector", f);
}

static void test_list() {
    int f = failures;
    list<int> l;
    for (int i = 0; i < 10; ++i) l.push_back(i * 2);
    l.push_front(-2);
    CHECK(l.size() == 11 && l.front() == -2 && l.back() == 18);
    l.pop_front();
    l.pop_back();
    CHECK(l.size() == 9 && l.front() == 0 && l.back() == 16);

    list<int> unsorted;
    for (int i = 0; i < 20; ++i) unsorted.push_back((i * 7) % 20);
    unsorted.sort();
    bool sorted = true;
    int prev = -1;
    for (auto it = unsorted.begin(); it != unsorted.end(); ++it) {
        if (*it < prev) sorted = false;
        prev = *it;
    }
    CHECK(sorted && unsorted.size() == 20);

    l.reverse();
    CHECK(l.front() == 16 && l.back() == 0);
    auto it = l.begin();
    ++it;
    it = l.erase(it);
    CHECK(l.size() == 8 && *it == 12);
    print_result("list", f);
}

static void test_stack_queue() {
    int f = failures;
    stack<int> s;
    for (int i = 0; i < 5; ++i) s.push(i);
    CHECK(s.size() == 5 && s.top() == 4);
    s.pop();
    CHECK(s.top() == 3 && s.size() == 4);
    while (!s.empty()) s.pop();
    CHECK(s.empty());

    queue<int> q;
    for (int i = 0; i < 5; ++i) q.push(i);
    CHECK(q.front() == 0 && q.back() == 4);
    q.pop();
    q.push(5);
    CHECK(q.front() == 1 && q.back() == 5 && q.size() == 5);
    print_result("stack / queue", f);
}

static void test_bitmap() {
    int f = failures;
    bitmap b(10, false);
    b.set(0);
    b.set(3);
    b.set(9);
    CHECK(b.size() == 10 && b.count() == 3 && b.test(0) && b.test(3) && b.test(9));
    CHECK(!b.test(1) && b.to_string() == "1001000001");
    b.reset(3);
    CHECK(!b.test(3) && b.count() == 2);
    b.push_back(true);
    CHECK(b.size() == 11 && b.test(10));
    b.resize(8);
    CHECK(b.size() == 8 && b.count() == 1);
    print_result("bitmap", f);
}

static void test_binary_tree() {
    int f = failures;
    binary_tree<int> a(1), b(2), c(3);
    binary_tree<int> ab = binary_tree<int>::join(std::move(a), std::move(b), 10);
    binary_tree<int> root = binary_tree<int>::join(std::move(ab), std::move(c), 20);
    CHECK(root.size() == 5 && root.height() == 3 && root.leaf_count() == 3);
    int sum = 0;
    root.preorder([&](const binary_tree<int>::node* n) { sum += n->value; });
    CHECK(sum == 36);
    print_result("binary_tree", f);
}

static void test_heaps() {
    int f = failures;
    binary_heap<int> h;
    int vals[] = {5, 1, 9, 3, 7, 2, 8};
    for (int x : vals) h.push(x);
    CHECK(h.size() == 7 && h.top() == 1);
    int expect[] = {1, 2, 3, 5, 7, 8, 9};
    for (int i = 0; i < 7; ++i) CHECK(h.pop() == expect[i]);
    CHECK(h.empty());

    priority_queue<int> pq;
    for (int x : vals) pq.push(x);
    for (int i = 0; i < 7; ++i) {
        CHECK(pq.top() == expect[i]);
        pq.pop();
    }
    CHECK(pq.empty());

    leftist_heap<int> lh;
    for (int x : vals) lh.push(x);
    leftist_heap<int> lh2;
    lh2.push(0);
    lh2.push(6);
    lh.merge(lh2);
    CHECK(lh.size() == 9 && lh.top() == 0);
    int order[] = {0, 1, 2, 3, 5, 6, 7, 8, 9};
    for (int i = 0; i < 9; ++i) {
        CHECK(lh.top() == order[i]);
        lh.pop();
    }
    CHECK(lh.empty());
    print_result("binary_heap / priority_queue / leftist_heap", f);
}

static void test_graph() {
    int f = failures;
    graph_matrix<int> g(5);
    g.add_edge(0, 1, 10);
    g.add_edge(1, 2, 20);
    g.add_edge(0, 2, 50);
    CHECK(g.size() == 5 && g.has_edge(0, 1) && g.has_edge(1, 0));
    CHECK(!g.has_edge(0, 3) && g.weight(1, 2) == 20);
    CHECK(g.undirected_edge_count() == 3);
    int sum = 0;
    g.for_each_neighbor(0, [&](std::size_t, int w) { sum += w; });
    CHECK(sum == 60);
    CHECK(g.remove_edge(0, 2) && !g.has_edge(2, 0));
    CHECK(g.undirected_edge_count() == 2);
    print_result("graph_matrix", f);
}

static void test_bst() {
    int f = failures;
    bst<int> t;
    for (int i = 0; i < 100; ++i) t.insert((i * 37) % 100);
    CHECK(t.size() == 100 && t.contains(42) && !t.contains(100));
    CHECK(!t.insert(42));
    auto keys = t.sorted_keys();
    CHECK(keys.size() == 100);
    for (int i = 1; i < 100; ++i) CHECK(keys[i - 1] < keys[i]);
    CHECK(t.erase(42) && !t.contains(42) && t.size() == 99);
    CHECK(!t.erase(42));
    int mn = -1, mx = -1;
    CHECK(t.min(mn) && t.max(mx) && mn == 0 && mx == 99);
    print_result("bst", f);
}

static void test_avl() {
    int f = failures;
    avl<int> t;
    for (int i = 0; i < 500; ++i) t.insert((i * 211) % 500);
    CHECK(t.size() == 500 && t.validate());
    CHECK(t.height() <= 15);
    for (int i = 0; i < 500; i += 2) CHECK(t.erase(i));
    CHECK(t.size() == 250 && t.validate());
    for (int i = 0; i < 500; ++i) CHECK(t.contains(i) == (i % 2 == 1));
    print_result("avl", f);
}

static void test_splay() {
    int f = failures;
    splay_tree<int> t;
    for (int i = 0; i < 300; ++i) t.insert((i * 101) % 300);
    CHECK(t.size() == 300 && t.validate());
    CHECK(t.find(150));
    CHECK(t.erase(150) && !t.contains(150) && t.validate());
    for (int i = 0; i < 300; i += 3) t.erase(i);
    CHECK(t.size() == 200 && t.validate());
    print_result("splay_tree", f);
}

static void test_rb() {
    int f = failures;
    rb_tree<int> t;
    for (int i = 0; i < 600; ++i) t.insert((i * 97) % 600);
    CHECK(t.size() == 600 && t.validate());
    for (int i = 0; i < 600; i += 2) CHECK(t.erase(i));
    CHECK(t.size() == 300 && t.validate());
    for (int i = 0; i < 600; ++i) CHECK(t.contains(i) == (i % 2 == 1));
    int prev = -1, count = 0;
    t.inorder([&](const int& k) {
        if (k <= prev) ++failures;
        prev = k;
        ++count;
    });
    CHECK(count == 300);
    print_result("rb_tree", f);
}

static void test_b_tree() {
    int f = failures;
    b_tree<int, 3> t;
    for (int i = 0; i < 400; ++i) t.insert((i * 71) % 400);
    CHECK(t.size() == 400 && t.validate());
    for (int i = 0; i < 400; ++i) CHECK(t.contains(i));
    int prev = -1, count = 0;
    t.traverse([&](const int& k) {
        if (k <= prev) ++failures;
        prev = k;
        ++count;
    });
    CHECK(count == 400);
    print_result("b_tree", f);
}

static void test_hash() {
    int f = failures;
    hash_table<std::string, int> h(8);
    for (int i = 0; i < 500; ++i) h.insert("k" + std::to_string(i), i);
    CHECK(h.size() == 500 && h.bucket_count() > 8 && h.load_factor() <= 1.0);
    int v = -1;
    CHECK(h.find("k250", v) && v == 250);
    CHECK(!h.insert("k250", 999) && h.find("k250", v) && v == 250);
    CHECK(h.contains("k499") && !h.contains("k500"));
    CHECK(h.erase("k250") && !h.contains("k250") && h.size() == 499);
    h["k250"] = 777;
    CHECK(h.contains("k250") && h.find("k250", v) && v == 777);
    print_result("hash_table", f);
}

static void test_skip_list() {
    int f = failures;
    skip_list<int> s;
    for (int i = 0; i < 500; ++i) s.insert((i * 173) % 500);
    CHECK(s.size() == 500 && s.validate());
    CHECK(s.contains(250) && !s.contains(500));
    for (int i = 0; i < 500; i += 2) CHECK(s.erase(i));
    CHECK(s.size() == 250 && s.validate());
    CHECK(!s.erase(999));
    print_result("skip_list", f);
}

int main() {
    std::cout << "mystl self test\n----------------\n";
    test_vector();
    test_list();
    test_stack_queue();
    test_bitmap();
    test_binary_tree();
    test_heaps();
    test_graph();
    test_bst();
    test_avl();
    test_splay();
    test_rb();
    test_b_tree();
    test_hash();
    test_skip_list();
    std::cout << "----------------\n";
    if (failures == 0) {
        std::cout << "ALL PASSED\n";
        return 0;
    }
    std::cout << failures << " CHECK(S) FAILED\n";
    return 1;
}
