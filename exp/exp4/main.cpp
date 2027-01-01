// 实验四：百万条计量检测记录排序
// 在 mystl::vector 上实现希尔、快速、归并、堆排序；支持 8 条演示、完整清单导出、
// 最近秩法分位数统计、九组基准与直接插入对比，以及选做的多路归并外部排序。
// 用法：
//   exp4                                     运行 8 条演示（希尔每趟结果、统计、导出 sorted.txt）
//   exp4 demo [file]                         指定演示文件
//   exp4 sort <input> <output>               按绝对误差升序导出完整清单
//   exp4 stats <file>                        排序后输出 P50/P95/P99/MAX/OUT
//   exp4 bench [bench_dir] [--runs N]        运行 9 组基准 + 1 万条直接插入对比
//   exp4 bench1 <file> [--runs N]            单个基准文件
//   exp4 external <input> [chunk_size] [out] 外部排序（默认每次 100000 条）
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <iomanip>
#include <chrono>
#include <utility>
#include <climits>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include "mystl/vector.h"
#include "mystl/binary_heap.h"

#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#endif

using mystl::vector;

// ------------------------- 记录与统计口径 -------------------------
struct Record {
    int id = 0;
    int station = 0;
    int error = 0;        // 带符号误差（微米）
};

static inline int key_of(const Record& r) { return r.error < 0 ? -r.error : r.error; }

struct SortStats {
    long long comparisons = 0; // 键比较次数（每比较两条记录的 |误差| 记 1）
    long long moves = 0;       // 记录搬移次数：写入数组元素或临时 Record 各记 1；swap 记 3
};

static inline bool less_rec(const Record& a, const Record& b, SortStats& st) {
    ++st.comparisons;
    return key_of(a) < key_of(b);
}

static inline void swap_rec(Record& a, Record& b, SortStats& st) {
    Record tmp = a;
    a = b;
    b = tmp;
    st.moves += 3;
}

struct Summary {
    std::size_t n = 0;
    int p50 = 0, p95 = 0, p99 = 0, max_abs = 0;
    long long over = 0;
};

// 最近秩法：p 分位数取已排序序列第 ceil(p*n) 项（位置从 1 开始）
static Summary summarize(const vector<Record>& sorted) {
    Summary s;
    s.n = sorted.size();
    if (s.n == 0) return s;
    auto kth = [&](long long p_num) -> int {
        long long pos = (p_num * static_cast<long long>(s.n) + 99) / 100; // ceil(p*n)
        if (pos < 1) pos = 1;
        if (pos > static_cast<long long>(s.n)) pos = static_cast<long long>(s.n);
        return key_of(sorted[static_cast<std::size_t>(pos - 1)]);
    };
    s.p50 = kth(50);
    s.p95 = kth(95);
    s.p99 = kth(99);
    s.max_abs = key_of(sorted.back());
    for (std::size_t i = 0; i < s.n; ++i)
        if (key_of(sorted[i]) > 100) ++s.over;
    return s;
}

static void print_summary(const Summary& s) {
    std::cout << "记录数=" << s.n
              << "  P50=" << s.p50
              << "  P95=" << s.p95
              << "  P99=" << s.p99
              << "  MAX=" << s.max_abs
              << "  OUT=" << s.over << "\n";
}

// ------------------------- 排序算法 -------------------------
static void insertion_range(vector<Record>& a, std::size_t lo, std::size_t hi, SortStats& st) {
    for (std::size_t i = lo + 1; i <= hi; ++i) {
        Record tmp = a[i];
        ++st.moves;
        std::size_t j = i;
        while (j > lo && less_rec(tmp, a[j - 1], st)) {
            a[j] = a[j - 1];
            ++st.moves;
            --j;
        }
        a[j] = tmp;
        ++st.moves;
    }
}

static void insertion_sort(vector<Record>& a, SortStats& st) {
    if (a.size() > 1) insertion_range(a, 0, a.size() - 1, st);
}

// 希尔排序：教材增量序列 2^k - 1（... 7, 3, 1）
static void shell_sort(vector<Record>& a, SortStats& st, bool print_passes = false,
                       std::ostream* out = nullptr) {
    const std::size_t n = a.size();
    if (n < 2) {
        if (print_passes && out) *out << "无需要排序的记录\n";
        return;
    }
    vector<std::size_t> gaps;
    for (std::size_t h = 1; h < n; h = h * 2 + 1) gaps.push_back(h);

    for (std::size_t gi = gaps.size(); gi-- > 0;) {
        const std::size_t gap = gaps[gi];
        for (std::size_t i = gap; i < n; ++i) {
            Record tmp = a[i];
            ++st.moves;
            std::size_t j = i;
            while (j >= gap && less_rec(tmp, a[j - gap], st)) {
                a[j] = a[j - gap];
                ++st.moves;
                j -= gap;
            }
            a[j] = tmp;
            ++st.moves;
        }
        if (print_passes && out) {
            *out << "增量 " << gap << " 后: ";
            for (std::size_t i = 0; i < n; ++i) {
                if (i) *out << ' ';
                *out << key_of(a[i]);
            }
            *out << "\n";
        }
    }
}

static void merge_range(vector<Record>& a, vector<Record>& aux, std::size_t lo, std::size_t hi,
                        SortStats& st) {
    if (lo >= hi) return;
    if (hi - lo + 1 <= 16) {
        insertion_range(a, lo, hi, st);
        return;
    }
    const std::size_t mid = lo + (hi - lo) / 2;
    merge_range(a, aux, lo, mid, st);
    merge_range(a, aux, mid + 1, hi, st);

    std::size_t i = lo, j = mid + 1, k = lo;
    while (i <= mid && j <= hi) {
        if (!less_rec(a[j], a[i], st)) {   // 相等时取左段，保持稳定
            aux[k++] = a[i++];
        } else {
            aux[k++] = a[j++];
        }
        ++st.moves;
    }
    while (i <= mid) { aux[k++] = a[i++]; ++st.moves; }
    while (j <= hi) { aux[k++] = a[j++]; ++st.moves; }
    for (std::size_t t = lo; t <= hi; ++t) {
        a[t] = aux[t];
        ++st.moves;
    }
}

static void merge_sort(vector<Record>& a, SortStats& st) {
    if (a.size() < 2) return;
    vector<Record> aux;
    aux.resize(a.size());
    merge_range(a, aux, 0, a.size() - 1, st);
}

// 快速排序：Hoare 分区（中间元素为基准值），小段切换插入排序
static void quick_range(vector<Record>& a, long long lo, long long hi, SortStats& st) {
    if (lo >= hi) return;
    if (hi - lo + 1 <= 16) {
        insertion_range(a, static_cast<std::size_t>(lo), static_cast<std::size_t>(hi), st);
        return;
    }
    const long long mid = lo + (hi - lo) / 2;
    Record pivot = a[static_cast<std::size_t>(mid)];
    ++st.moves;
    const int pkey = key_of(pivot);

    long long i = lo - 1;
    long long j = hi + 1;
    for (;;) {
        do {
            ++i;
            ++st.comparisons;
        } while (key_of(a[static_cast<std::size_t>(i)]) < pkey);
        do {
            --j;
            ++st.comparisons;
        } while (key_of(a[static_cast<std::size_t>(j)]) > pkey);
        if (i >= j) break;
        swap_rec(a[static_cast<std::size_t>(i)], a[static_cast<std::size_t>(j)], st);
    }
    quick_range(a, lo, j, st);
    quick_range(a, j + 1, hi, st);
}

static void quick_sort(vector<Record>& a, SortStats& st) {
    if (a.size() > 1) quick_range(a, 0, static_cast<long long>(a.size()) - 1, st);
}

// 堆排序：原地大顶堆（按 |误差| 比较）
static void heap_sort(vector<Record>& a, SortStats& st) {
    const std::size_t n = a.size();
    if (n < 2) return;

    auto sift_down = [&](std::size_t start, std::size_t end) {
        std::size_t i = start;
        for (;;) {
            std::size_t l = i * 2 + 1;
            if (l >= end) break;
            std::size_t best = l;
            std::size_t r = l + 1;
            if (r < end && less_rec(a[best], a[r], st)) best = r;
            if (less_rec(a[i], a[best], st)) {
                swap_rec(a[i], a[best], st);
                i = best;
            } else {
                break;
            }
        }
    };

    for (std::size_t i = n / 2; i > 0; --i) sift_down(i - 1, n);
    for (std::size_t end = n - 1; end > 0; --end) {
        swap_rec(a[0], a[end], st);
        sift_down(0, end);
    }
}

static bool is_sorted_by_key(const vector<Record>& a) {
    for (std::size_t i = 1; i < a.size(); ++i)
        if (key_of(a[i - 1]) > key_of(a[i])) return false;
    return true;
}

// ------------------------- 文件读写 -------------------------
static bool read_records(const std::string& path, vector<Record>& out, std::string& error) {
    std::ifstream in(path);
    if (!in) {
        error = "无法打开输入文件: " + path;
        return false;
    }
    long long n = 0;
    if (!(in >> n) || n < 0) {
        error = "输入文件格式错误（首行应为记录数 n）: " + path;
        return false;
    }
    out.clear();
    out.reserve(static_cast<std::size_t>(n));
    for (long long i = 0; i < n; ++i) {
        Record r;
        if (!(in >> r.id >> r.station >> r.error)) {
            error = "记录不足或格式错误（第 " + std::to_string(i + 2) + " 行）: " + path;
            return false;
        }
        out.push_back(r);
    }
    return true;
}

static bool ensure_parent_dir(const std::string& path) {
    std::filesystem::path p(path);
    std::filesystem::path parent = p.parent_path();
    if (parent.empty()) return true;
    std::error_code ec;
    std::filesystem::create_directories(parent, ec);
    return !ec;
}

static bool write_records(const std::string& path, const vector<Record>& records) {
    ensure_parent_dir(path);
    std::ofstream out(path);
    if (!out) return false;
    out << records.size() << "\n";
    for (std::size_t i = 0; i < records.size(); ++i) {
        const Record& r = records[i];
        out << r.id << ' ' << r.station << ' ' << r.error << "\n";
    }
    return static_cast<bool>(out);
}

static void print_sorted(const vector<Record>& a) {
    std::cout << a.size() << "\n";
    for (std::size_t i = 0; i < a.size(); ++i)
        std::cout << a[i].id << ' ' << a[i].station << ' ' << a[i].error << "\n";
}

// ------------------------- 演示 -------------------------
static int run_demo(const std::string& path) {
    vector<Record> records;
    std::string err;
    if (!read_records(path, records, err)) {
        // 数据包未解压时使用任务书中的 8 条记录，保证入口可直接演示
        std::cout << "提示: " << err << "，改用内置 8 条演示记录。\n";
        records.clear();
        const int demo[8][3] = {
            {1, 1, 8}, {2, 2, -1}, {3, 1, 7}, {4, 2, -2},
            {5, 1, 6}, {6, 2, -3}, {7, 1, 5}, {8, 2, -4}
        };
        for (const auto& d : demo) records.push_back(Record{d[0], d[1], d[2]});
    }
    if (records.empty()) {
        std::cout << "没有可排序的记录\n";
        return 1;
    }

    std::cout << "=== 8 条记录希尔排序演示（按绝对误差升序）===\n";
    std::cout << "原始绝对误差: ";
    for (std::size_t i = 0; i < records.size(); ++i) {
        if (i) std::cout << ' ';
        std::cout << key_of(records[i]);
    }
    std::cout << "\n";

    vector<Record> sorted = records;
    SortStats st;
    shell_sort(sorted, st, true, &std::cout);
    std::cout << "希尔排序比较次数: " << st.comparisons << "，搬移次数: " << st.moves << "\n";

    std::cout << "排序后完整记录（编号 工位 带符号误差）:\n";
    print_sorted(sorted);

    Summary s = summarize(sorted);
    std::cout << "统计: ";
    print_summary(s);

    std::string out_path = "exp/exp4/data/sorted.txt";
    if (write_records(out_path, sorted))
        std::cout << "已导出排序清单: " << out_path << "\n";
    else
        std::cout << "提示: 无法写入 " << out_path << "（可手动指定输出路径）\n";
    return 0;
}

// ------------------------- 基准测试 -------------------------
template <class SortFn>
static void bench_one(const std::string& name, SortFn sortfn, const vector<Record>& original,
                      int runs, bool& all_sorted) {
    vector<double> times;
    SortStats stats;
    for (int r = 0; r < runs; ++r) {
        vector<Record> work = original;        // 从原始序列副本开始，复制不计时
        SortStats cur;
        auto t0 = std::chrono::steady_clock::now();
        sortfn(work, cur);
        auto t1 = std::chrono::steady_clock::now();
        times.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
        stats = cur;
        if (!is_sorted_by_key(work)) all_sorted = false;
    }
    for (std::size_t i = 0; i < times.size(); ++i)
        for (std::size_t j = i + 1; j < times.size(); ++j)
            if (times[j] < times[i]) std::swap(times[i], times[j]);
    double median = times[times.size() / 2];

    std::cout << "  " << std::left << std::setw(16) << name << std::right
              << " 比较=" << std::setw(12) << stats.comparisons
              << " 搬移=" << std::setw(12) << stats.moves
              << " 中位耗时=" << std::fixed << std::setprecision(3) << std::setw(9) << median << " ms"
              << std::defaultfloat << "\n";
}

static int run_bench_file(const std::string& path, int runs, bool with_insertion, bool print_stats) {
    vector<Record> records;
    std::string err;
    if (!read_records(path, records, err)) {
        std::cerr << err << "\n";
        return 1;
    }
    std::cout << "\n[" << path << "  n=" << records.size() << "  runs=" << runs << "]\n";
    bool all_sorted = true;

    bench_one("shell", [](vector<Record>& a, SortStats& s) { shell_sort(a, s); }, records, runs, all_sorted);
    bench_one("quick", [](vector<Record>& a, SortStats& s) { quick_sort(a, s); }, records, runs, all_sorted);
    bench_one("merge", [](vector<Record>& a, SortStats& s) { merge_sort(a, s); }, records, runs, all_sorted);
    bench_one("heap", [](vector<Record>& a, SortStats& s) { heap_sort(a, s); }, records, runs, all_sorted);
    if (with_insertion)
        bench_one("insertion", [](vector<Record>& a, SortStats& s) { insertion_sort(a, s); }, records, runs, all_sorted);

    std::cout << "  校验: " << (all_sorted ? "全部按绝对误差升序" : "发现逆序，失败") << "\n";

    if (print_stats && !records.empty()) {
        // 复核统计量：用归并排序后的结果计算（正式求解不调用标准库排序）
        SortStats st;
        vector<Record> sorted = records;
        merge_sort(sorted, st);
        std::cout << "  统计: ";
        print_summary(summarize(sorted));
    }
    return all_sorted ? 0 : 1;
}

static int run_bench(const std::string& dir, int runs) {
    const char* patterns[] = {"random", "nearly_sorted", "by_station"};
    const long long sizes[] = {10000, 100000, 1000000};

    std::cout << "================ 1 万条：希尔 vs 直接插入 ================\n";
    for (const char* pat : patterns) {
        std::string path = dir + "/" + pat + "_10000.txt";
        vector<Record> records;
        std::string err;
        if (!read_records(path, records, err)) {
            std::cerr << err << "\n";
            return 1;
        }
        std::cout << "\n[" << path << "  n=" << records.size() << "]\n";
        bool ok = true;
        bench_one("insertion", [](vector<Record>& a, SortStats& s) { insertion_sort(a, s); }, records, runs, ok);
        bench_one("shell", [](vector<Record>& a, SortStats& s) { shell_sort(a, s); }, records, runs, ok);
        std::cout << "  校验: " << (ok ? "通过" : "失败") << "\n";
        if (!ok) return 1;
    }

    std::cout << "\n================ 必做 9 组基准 ================\n";
    bool ok_all = true;
    for (long long n : sizes) {
        for (const char* pat : patterns) {
            std::string path = dir + "/" + pat + "_" + std::to_string(n) + ".txt";
            bool print_stats = (n == 1000000 && std::string(pat) == "random");
            if (run_bench_file(path, runs, false, print_stats) != 0) ok_all = false;
        }
    }
    std::cout << "\n================ 基准结束: " << (ok_all ? "全部通过" : "存在失败") << " ================\n";
    return ok_all ? 0 : 1;
}

// ------------------------- 选做：外部排序 -------------------------
#ifdef _WIN32
static std::size_t peak_working_set_bytes() {
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc)))
        return static_cast<std::size_t>(pmc.PeakWorkingSetSize);
    return 0;
}
#else
static std::size_t peak_working_set_bytes() { return 0; }
#endif

struct MergeItem {
    Record rec;
    int run;
};

struct MergeCmp {
    // 键小者优先；相等时段号小者优先
    bool operator()(const MergeItem& a, const MergeItem& b) const {
        int ka = key_of(a.rec), kb = key_of(b.rec);
        if (ka != kb) return ka < kb;
        return a.run < b.run;
    }
};

static inline unsigned long long rec_hash(const Record& r) {
    unsigned long long x = static_cast<unsigned int>(r.id) * 0x9E3779B97F4A7C15ULL;
    x ^= static_cast<unsigned long long>(static_cast<unsigned int>(r.station)) * 0xC2B2AE3D27D4EB4FULL;
    x ^= static_cast<unsigned long long>(static_cast<unsigned int>(r.error)) * 0x165667B19E3779F9ULL;
    x ^= x >> 29;
    return x;
}

static int run_external(const std::string& input_path, std::size_t chunk_size,
                        const std::string& output_path) {
    if (chunk_size == 0) chunk_size = 100000;
    auto start = std::chrono::steady_clock::now();

    std::ifstream in(input_path);
    if (!in) {
        std::cerr << "无法打开输入文件: " << input_path << "\n";
        return 1;
    }
    long long total_n = 0;
    if (!(in >> total_n) || total_n < 0) {
        std::cerr << "输入文件格式错误（首行应为记录数 n）\n";
        return 1;
    }
    const std::size_t total = static_cast<std::size_t>(total_n);
    if (total == 0) {
        std::cerr << "输入为空\n";
        return 1;
    }

    std::string run_dir = "build/exp4_runs";
    ensure_parent_dir(run_dir + "/x");
    vector<std::string> run_files;
    unsigned long long temp_bytes = 0;
    unsigned long long checksum_in = 0;
    std::size_t read_count = 0;

    // 1) 每次最多读入 chunk_size 条，分段排序后写入临时文件
    while (read_count < total) {
        vector<Record> chunk;
        chunk.reserve(chunk_size);
        while (chunk.size() < chunk_size && read_count < total) {
            Record r;
            if (!(in >> r.id >> r.station >> r.error)) {
                std::cerr << "输入记录数少于首行声明（已读 " << read_count << " 条）\n";
                return 1;
            }
            chunk.push_back(r);
            checksum_in += rec_hash(r);
            ++read_count;
        }
        SortStats st;
        merge_sort(chunk, st);

        std::string rf = run_dir + "/run_" + std::to_string(run_files.size()) + ".tmp";
        std::ofstream out(rf, std::ios::binary);
        if (!out) {
            std::cerr << "无法写入临时段: " << rf << "\n";
            return 1;
        }
        for (std::size_t i = 0; i < chunk.size(); ++i)
            out << chunk[i].id << ' ' << chunk[i].station << ' ' << chunk[i].error << "\n";
        out.close();
        if (!out) {
            std::cerr << "写入临时段失败: " << rf << "\n";
            return 1;
        }
        std::error_code ec;
        auto sz = std::filesystem::file_size(rf, ec);
        temp_bytes += ec ? 0 : static_cast<unsigned long long>(sz);
        run_files.push_back(rf);
    }
    in.close();

    // 2) 多路归并：优先队列中每段只保留一条候选记录
    const std::size_t k = run_files.size();
    vector<std::ifstream> streams;
    streams.resize(k);
    for (std::size_t i = 0; i < k; ++i) {
        streams[i].open(run_files[i]);
        if (!streams[i]) {
            std::cerr << "无法读取临时段: " << run_files[i] << "\n";
            return 1;
        }
    }

    mystl::priority_queue<MergeItem, MergeCmp> pq;
    for (std::size_t i = 0; i < k; ++i) {
        MergeItem it;
        it.run = static_cast<int>(i);
        if (streams[i] >> it.rec.id >> it.rec.station >> it.rec.error) pq.push(std::move(it));
    }

    ensure_parent_dir(output_path);
    std::ofstream out(output_path);
    if (!out) {
        std::cerr << "无法写入输出文件: " << output_path << "\n";
        return 1;
    }
    out << total << "\n";
    std::size_t written = 0;
    int last_key = -1;
    bool order_ok = true;
    unsigned long long checksum_out = 0;

    while (!pq.empty()) {
        MergeItem it = pq.pop_top();
        int ky = key_of(it.rec);
        if (ky < last_key) order_ok = false;
        last_key = ky;

        out << it.rec.id << ' ' << it.rec.station << ' ' << it.rec.error << "\n";
        ++written;
        checksum_out += rec_hash(it.rec);

        MergeItem next;
        next.run = it.run;
        if (streams[it.run] >> next.rec.id >> next.rec.station >> next.rec.error)
            pq.push(std::move(next));
    }
    out.close();
    if (!out) {
        std::cerr << "写入输出文件失败: " << output_path << "\n";
        return 1;
    }

    // 3) 清理临时分段并输出统计
    for (std::size_t i = 0; i < run_files.size(); ++i) {
        std::error_code ec;
        std::filesystem::remove(run_files[i], ec);
    }

    auto end = std::chrono::steady_clock::now();
    double seconds = std::chrono::duration<double>(end - start).count();
    std::size_t peak = peak_working_set_bytes();

    bool complete = (written == total) && (checksum_in == checksum_out);
    std::cout << "=== 外部排序完成 ===\n";
    std::cout << "记录数: " << total << "\n";
    std::cout << "分段数: " << k << "（每次最多读入 " << chunk_size << " 条）\n";
    std::cout << "临时段总空间: " << temp_bytes << " 字节（"
              << std::fixed << std::setprecision(2)
              << static_cast<double>(temp_bytes) / (1024.0 * 1024.0) << " MiB）\n";
    std::cout << "输出文件: " << output_path << "\n";
    std::cout << "输出条数: " << written << "（" << (complete ? "与输入一致" : "不一致/不完整") << "）\n";
    std::cout << "顺序校验: " << (order_ok ? "按绝对误差升序" : "失败") << "\n";
    std::cout << "总耗时: " << std::setprecision(3) << seconds << " s\n";
    std::cout << "进程峰值工作集: " << peak << " 字节（"
              << std::setprecision(2) << static_cast<double>(peak) / (1024.0 * 1024.0)
              << " MiB）\n";
    return (complete && order_ok) ? 0 : 1;
}

int main(int argc, char** argv) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    if (argc == 1) {
        return run_demo("exp/exp4/data/readings_demo.txt");
    }
    std::string cmd = argv[1];
    if (cmd == "--help" || cmd == "-h") {
        std::cout << "用法:\n"
                  << "  exp4                                   8 条演示\n"
                  << "  exp4 demo [file]\n"
                  << "  exp4 sort <input> <output>\n"
                  << "  exp4 stats <file>\n"
                  << "  exp4 bench [bench_dir] [--runs N]\n"
                  << "  exp4 bench1 <file> [--runs N]\n"
                  << "  exp4 external <input> [chunk_size] [out]\n";
        return 0;
    }
    if (cmd == "demo") {
        std::string p = (argc >= 3) ? argv[2] : "exp/exp4/data/readings_demo.txt";
        return run_demo(p);
    }
    if (cmd == "sort" || cmd == "stats") {
        if ((cmd == "sort" && argc < 4) || (cmd == "stats" && argc < 3)) {
            std::cerr << "参数不足\n";
            return 1;
        }
        vector<Record> records;
        std::string err;
        if (!read_records(argv[2], records, err)) {
            std::cerr << err << "\n";
            return 1;
        }
        SortStats st;
        merge_sort(records, st);
        if (!is_sorted_by_key(records)) {
            std::cerr << "排序校验失败\n";
            return 1;
        }
        std::cout << "文件: " << argv[2] << "\n";
        print_summary(summarize(records));
        if (cmd == "sort") {
            if (!write_records(argv[3], records)) {
                std::cerr << "无法写入输出文件: " << argv[3] << "\n";
                return 1;
            }
            std::cout << "已导出完整清单: " << argv[3] << "\n";
        }
        return 0;
    }
    if (cmd == "bench" || cmd == "bench1") {
        std::string dir = "exp/exp4/data/benchmark";
        std::string file;
        int runs = 3;
        int pos = 2;
        if (cmd == "bench1" && argc >= 3 && argv[2][0] != '-') {
            file = argv[2];
            pos = 3;
        } else if (cmd == "bench" && argc >= 3 && argv[2][0] != '-') {
            dir = argv[2];
            pos = 3;
        }
        for (int i = pos; i < argc; ++i) {
            if (std::string(argv[i]) == "--runs" && i + 1 < argc) {
                runs = std::atoi(argv[++i]);
                if (runs < 1) runs = 1;
            }
        }
        if (cmd == "bench1") {
            if (file.empty()) {
                std::cerr << "用法: exp4 bench1 <file> [--runs N]\n";
                return 1;
            }
            return run_bench_file(file, runs, true, true);
        }
        return run_bench(dir, runs);
    }
    if (cmd == "external") {
        if (argc < 3) {
            std::cerr << "用法: exp4 external <input> [chunk_size] [out]\n";
            return 1;
        }
        std::size_t chunk = 100000;
        if (argc >= 4) chunk = static_cast<std::size_t>(std::strtoull(argv[3], nullptr, 10));
        std::string out = (argc >= 5) ? argv[4] : "exp/exp4/data/sorted_external.txt";
        return run_external(argv[2], chunk, out);
    }
    std::cerr << "未知命令: " << cmd << "\n";
    return 1;
}
