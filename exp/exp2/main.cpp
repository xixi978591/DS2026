// 实验二：Huffman 文本编解码
// 仅统计 A-Z（统一转小写）；用 mystl 二叉树与完全二叉堆优先级队列建树；
// 用 mystl::bitmap 保存码字与编码位串，并按有效位数解码。
// 用法：
//   exp2                                    内置演示（aaabbc、aaaa、avalon 演讲频数、空语料、未收录字母）
//   exp2 <corpus_file> <text>               从语料文件统计频数，编码 text
//   exp2 <corpus_file> @<text_file>         从语料文件统计频数，编码文本文件
//   exp2 --self <file>                      同一文件既作语料又作待编码文本（如 tiny_aaabbc.txt）
//   exp2 --freq <freq_file> <text>          从 26 行“字母 频数”频数表建树（如 avalon_frequencies.txt）
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <cctype>
#include <utility>
#include "mystl/binary_tree.h"
#include "mystl/binary_heap.h"
#include "mystl/bitmap.h"

// ------ 结点负载与优先级 ------ 
struct Symbol {
    long long weight = 0;
    int id = 0;       // 入队序号，用于同权重的确定性打破平局
    char ch = 0;      // 叶子为 'a'..'z'，内部结点为 0
};

// priority_queue 约定：cmp(a, b) == true 表示 a 的优先级高于 b。
// 这里权重越小优先级越高；权重相同时入队序号越小优先级越高。
struct SymbolCmp {
    bool operator()(const mystl::binary_tree<Symbol>& a,
                    const mystl::binary_tree<Symbol>& b) const {
        const Symbol& x = a.root()->value;
        const Symbol& y = b.root()->value;
        if (x.weight != y.weight) return x.weight < y.weight;
        return x.id < y.id;
    }
};

using Tree = mystl::binary_tree<Symbol>;

struct LetterCode {
    bool present = false;
    long long freq = 0;
    mystl::bitmap bits;
    std::size_t len = 0;
};

static bool is_letter(unsigned char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

static char lower_letter(unsigned char c) {
    if (c >= 'A' && c <= 'Z') return static_cast<char>(c - 'A' + 'a');
    return static_cast<char>(c);
}

// 只保留英文字母并转小写，作为编码与回验的统一文本
static std::string filter_letters(const std::string& text) {
    std::string out;
    out.reserve(text.size());
    for (unsigned char c : text) {
        if (is_letter(c)) out.push_back(lower_letter(c));
    }
    return out;
}

static void count_letters(const std::string& text, long long freq[26]) {
    for (int i = 0; i < 26; ++i) freq[i] = 0;
    for (unsigned char c : text) {
        if (is_letter(c)) ++freq[lower_letter(c) - 'a'];
    }
}

static bool read_file_all(const std::string& path, std::string& out) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    std::ostringstream ss;
    ss << in.rdbuf();
    out = ss.str();
    return true;
}

// 从 26 项频数建树；空频数返回空树
static Tree build_tree(const long long freq[26], std::size_t& leaf_count) {
    mystl::priority_queue<Tree, SymbolCmp> pq;
    int next_id = 0;
    leaf_count = 0;
    for (int i = 0; i < 26; ++i) {
        if (freq[i] > 0) {
            pq.push(Tree(Symbol{freq[i], next_id++, static_cast<char>('a' + i)}));
            ++leaf_count;
        }
    }
    if (pq.empty()) return Tree();
    while (pq.size() > 1) {
        Tree a = pq.pop_top();
        Tree b = pq.pop_top();
        Symbol merged;
        merged.weight = a.root()->value.weight + b.root()->value.weight;
        merged.id = next_id++;
        merged.ch = 0;
        Tree parent = Tree::join(std::move(a), std::move(b), merged);
        pq.push(std::move(parent));
    }
    return pq.pop_top();
}

static void dfs_codes(const Tree::node* x, mystl::bitmap& path, LetterCode table[26]) {
    if (!x) return;
    if (!x->left && !x->right) {
        int idx = x->value.ch - 'a';
        table[idx].present = true;
        table[idx].freq = x->value.weight;
        table[idx].bits = path;
        table[idx].len = path.size();
        return;
    }
    path.push_back(false);                    // 左分支记 0
    dfs_codes(x->left, path, table);
    path.resize(path.size() - 1);
    path.push_back(true);                     // 右分支记 1
    dfs_codes(x->right, path, table);
    path.resize(path.size() - 1);
}

static void build_code_table(const Tree& tree, LetterCode table[26]) {
    for (int i = 0; i < 26; ++i) table[i] = LetterCode();
    if (tree.empty()) return;
    const Tree::node* root = tree.root();
    if (!root->left && !root->right) {
        // 单字母语料：约定该字母编码为 0
        int idx = root->value.ch - 'a';
        table[idx].present = true;
        table[idx].freq = root->value.weight;
        table[idx].bits.push_back(false);
        table[idx].len = 1;
        return;
    }
    mystl::bitmap path;
    dfs_codes(root, path, table);
}

struct EncodeResult {
    bool ok = false;
    mystl::bitmap bits;
    std::size_t valid_len = 0;
    std::string filtered;
    std::string error;
};

static EncodeResult encode_text(const std::string& text, const LetterCode table[26]) {
    EncodeResult r;
    r.filtered = filter_letters(text);
    for (unsigned char c : r.filtered) {
        int idx = c - 'a';
        if (!table[idx].present) {
            r.ok = false;
            r.error = "码表未收录字母 '" + std::string(1, static_cast<char>(c)) + "'";
            return r;
        }
        for (std::size_t j = 0; j < table[idx].len; ++j)
            r.bits.push_back(table[idx].bits.test(j));
    }
    r.valid_len = r.bits.size();
    r.ok = true;
    return r;
}

static bool decode_bits(const Tree& tree, const mystl::bitmap& bits, std::size_t valid_len,
                        std::string& out, std::string& error) {
    out.clear();
    error.clear();
    if (valid_len > bits.size()) {
        error = "有效位数超过位串长度";
        return false;
    }
    if (tree.empty()) {
        if (valid_len == 0) return true;
        error = "空树无法解码非空位串";
        return false;
    }
    const Tree::node* root = tree.root();
    if (!root->left && !root->right) {
        // 单字母情形：每一位都必须是 0，且每个 0 解出一个字母
        for (std::size_t i = 0; i < valid_len; ++i) {
            if (bits.test(i)) {
                error = "单字母码表中出现非法位 1";
                return false;
            }
            out.push_back(root->value.ch);
        }
        return true;
    }
    const Tree::node* cur = root;
    for (std::size_t i = 0; i < valid_len; ++i) {
        cur = bits.test(i) ? cur->right : cur->left;
        if (!cur) {
            error = "位串包含非法路径";
            return false;
        }
        if (!cur->left && !cur->right) {
            out.push_back(cur->value.ch);
            cur = root;
        }
    }
    if (cur != root) {
        error = "位串在码字中间结束（截断）";
        return false;
    }
    return true;
}

static std::string code_string(const LetterCode& c) {
    return c.bits.to_string(c.len);
}

static int run_case(const std::string& title, const long long freq[26], const std::string& text) {
    std::cout << "\n===== " << title << " =====\n";
    std::size_t leaf_count = 0;
    Tree tree = build_tree(freq, leaf_count);
    if (tree.empty()) {
        std::cout << "错误：空语料（没有可统计的 A-Z 字母）\n";
        return 0;
    }

    LetterCode table[26];
    build_code_table(tree, table);

    std::cout << "字母频数:\n";
    for (int i = 0; i < 26; ++i)
        if (table[i].present) std::cout << static_cast<char>('a' + i) << ' ' << table[i].freq << "\n";

    std::cout << "码表（字母 频数 码字）:\n";
    unsigned long long payload = 0;
    for (int i = 0; i < 26; ++i) {
        if (!table[i].present) continue;
        std::cout << static_cast<char>('a' + i) << ' ' << table[i].freq << ' '
                  << code_string(table[i]) << "\n";
        payload += static_cast<unsigned long long>(table[i].freq) * table[i].len;
    }
    std::cout << "按频数计算的全文有效载荷: " << payload << " 位\n";

    EncodeResult enc = encode_text(text, table);
    if (!enc.ok) {
        std::cout << "错误：" << enc.error << "\n";
        return 0;
    }
    std::cout << "过滤后待编码文本: " << enc.filtered << "\n";
    std::cout << "编码位串: " << (enc.valid_len ? enc.bits.to_string(enc.valid_len) : "(空)") << "\n";
    std::cout << "有效位数: " << enc.valid_len << "\n";

    std::string decoded, error;
    if (!decode_bits(tree, enc.bits, enc.valid_len, decoded, error)) {
        std::cout << "解码错误：" << error << "\n";
        return 1;
    }
    std::cout << "解码文本: " << (decoded.empty() ? "(空)" : decoded) << "\n";
    std::cout << "回验: " << (decoded == enc.filtered ? "通过（与过滤后待编码文本一致）" : "不一致") << "\n";
    return decoded == enc.filtered ? 0 : 1;
}

static int run_self_file(const std::string& path) {
    std::string content;
    if (!read_file_all(path, content)) {
        std::cerr << "无法打开文件: " << path << "\n";
        return 1;
    }
    long long freq[26];
    count_letters(content, freq);
    return run_case("同一文件作语料与文本: " + path, freq, content);
}

static int run_freq_file(const std::string& path, const std::string& text) {
    std::ifstream in(path);
    if (!in) {
        std::cerr << "无法打开频数文件: " << path << "\n";
        return 1;
    }
    long long freq[26] = {0};
    std::string letter;
    long long cnt;
    int lines = 0;
    while (in >> letter >> cnt) {
        if (letter.size() != 1 || !is_letter(static_cast<unsigned char>(letter[0]))) {
            std::cerr << "频数表格式错误（应为“小写字母 频数”）\n";
            return 1;
        }
        char c = lower_letter(static_cast<unsigned char>(letter[0]));
        freq[c - 'a'] = cnt;
        ++lines;
    }
    if (lines == 0) {
        std::cerr << "频数表为空\n";
        return 1;
    }
    long long total = 0;
    for (int i = 0; i < 26; ++i) total += freq[i];
    std::cout << "频数表 " << path << "：共 " << lines << " 个字母，总计 " << total << " 个字母\n";
    return run_case("频数表建树: " + path, freq, text);
}

static int run_corpus_file(const std::string& path, const std::string& text) {
    std::string content;
    if (!read_file_all(path, content)) {
        std::cerr << "无法打开语料文件: " << path << "\n";
        return 1;
    }
    long long freq[26];
    count_letters(content, freq);
    int kinds = 0;
    for (int i = 0; i < 26; ++i) if (freq[i] > 0) ++kinds;
    std::cout << "语料 " << path << "：共 " << content.size() << " 字节，出现 " << kinds << " 种字母\n";
    return run_case("正文语料建树: " + path, freq, text);
}

int main(int argc, char** argv) {
    if (argc == 1) {
        // 1) 练习语料（存在时）：统计频数并编码
        std::string corpus;
        if (read_file_all("exp/exp2/data/training_letters.txt", corpus)) {
            long long freq[26];
            count_letters(corpus, freq);
            int kinds = 0;
            for (int i = 0; i < 26; ++i) if (freq[i] > 0) ++kinds;
            std::cout << "语料 exp/exp2/data/training_letters.txt：共 " << corpus.size()
                      << " 字节，出现 " << kinds << " 种字母\n";
            run_case("training_letters.txt 统计频数并编码",
                     freq, "The quick brown fox jumps over the lazy dog.");
        }

        // 2) aaabbc：有效位数 9，解码恢复 aaabbc
        long long f_aaabbc[26] = {0};
        f_aaabbc['a' - 'a'] = 3; f_aaabbc['b' - 'a'] = 2; f_aaabbc['c' - 'a'] = 1;
        run_case("语料 aaabbc，编码 aaabbc", f_aaabbc, "aaabbc");

        // 3) 单字母语料 aaaa，编码 aa -> 码字 0，位串 00，解码 aa
        long long f_aaaa[26] = {0};
        f_aaaa[0] = 4;
        run_case("单字母语料 aaaa，编码 aa", f_aaaa, "aa");

        // 4) 演讲参考频数（若数据包存在）
        std::string freq_path = "exp/exp2/data/avalon_frequencies.txt";
        std::ifstream probe(freq_path);
        if (probe) {
            probe.close();
            run_freq_file(freq_path, "Dream!");
        } else {
            std::cout << "\n（未找到 " << freq_path << "，跳过演讲频数演示；请先解压数据包）\n";
        }

        // 5) 空语料
        long long f_empty[26] = {0};
        run_case("空语料", f_empty, "abc");

        // 6) 码表未收录字母
        long long f_abc[26] = {0};
        f_abc[0] = 1; f_abc[1] = 1; f_abc[2] = 1;
        run_case("码表未收录字母（语料 abc，待编码 abz）", f_abc, "abz");
        return 0;
    }

    std::string arg1 = argv[1];
    if (arg1 == "--self") {
        if (argc < 3) {
            std::cerr << "用法: exp2 --self <file>\n";
            return 1;
        }
        return run_self_file(argv[2]);
    }
    if (arg1 == "--freq") {
        if (argc < 4) {
            std::cerr << "用法: exp2 --freq <freq_file> <text>\n";
            return 1;
        }
        return run_freq_file(argv[2], argv[3]);
    }
    if (arg1 == "--help" || arg1 == "-h") {
        std::cout << "用法:\n"
                  << "  exp2\n"
                  << "  exp2 <corpus_file> <text>\n"
                  << "  exp2 <corpus_file> @<text_file>\n"
                  << "  exp2 --self <file>\n"
                  << "  exp2 --freq <freq_file> <text>\n";
        return 0;
    }
    if (argc < 3) {
        std::cerr << "用法: exp2 <corpus_file> <text>\n";
        return 1;
    }
    std::string text = argv[2];
    if (!text.empty() && text[0] == '@') {
        std::string content;
        if (!read_file_all(text.substr(1), content)) {
            std::cerr << "无法打开待编码文本文件: " << text.substr(1) << "\n";
            return 1;
        }
        text = content;
    }
    return run_corpus_file(arg1, text);
}
