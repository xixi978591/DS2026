// 实验三：中国计量大学校园导航
// 用 mystl::graph_matrix 建图：自编队列 BFS 求最少路段，Dijkstra 求最短距离；
// 记录前驱还原路径，支持经停点、关闭/恢复双向道路以及错误处理。
// 用法：
//   exp3                                  默认地图：先运行内置演示，再进入交互模式
//   exp3 --demo                           只运行内置演示（含不可达测试地图）
//   exp3 --map <map_file>                 指定地图并进入交互模式
//   exp3 --script <cmd_file>              从命令文件逐行执行（如 exp/exp3/data/demo_commands.txt）
//   exp3 --map <map_file> --script <cmd_file>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <cctype>
#include <climits>
#include <utility>
#include "mystl/vector.h"
#include "mystl/queue.h"
#include "mystl/graph_matrix.h"

#ifdef _WIN32
#include <windows.h>
#endif

using mystl::vector;
using mystl::queue;
using mystl::graph_matrix;

struct MapData {
    std::size_t n = 0;
    vector<std::string> codes;
    vector<std::string> names;
    graph_matrix<int> graph;

    struct Edge {
        int u;
        int v;
        int w;
    };
    vector<Edge> original_edges;

    int find_exact(const std::string& code) const {
        for (std::size_t i = 0; i < codes.size(); ++i)
            if (codes[i] == code) return static_cast<int>(i);
        return -1;
    }

    // 接受 "01" 或 "1" 这类写法：先精确匹配，再按编号宽度补前导零
    int find_node(const std::string& token) const {
        int idx = find_exact(token);
        if (idx >= 0) return idx;
        bool digits = !token.empty();
        for (unsigned char c : token) if (!std::isdigit(c)) { digits = false; break; }
        if (!digits) return -1;
        std::string padded = token;
        while (padded.size() < codes[0].size()) padded.insert(padded.begin(), '0');
        return find_exact(padded);
    }

    int find_edge(int u, int v) const {
        for (std::size_t i = 0; i < original_edges.size(); ++i) {
            const Edge& e = original_edges[i];
            if ((e.u == u && e.v == v) || (e.u == v && e.v == u)) return static_cast<int>(i);
        }
        return -1;
    }
};

static bool load_map(const std::string& path, MapData& map, std::string& error) {
    std::ifstream in(path);
    if (!in) {
        error = "无法打开地图文件: " + path;
        return false;
    }
    long long n = 0, m = 0;
    if (!(in >> n >> m) || n <= 0 || m < 0) {
        error = "地图文件格式错误（首行应为 地点数 道路数）";
        return false;
    }
    map = MapData();
    map.n = static_cast<std::size_t>(n);
    map.codes.reserve(map.n);
    map.names.reserve(map.n);
    for (long long i = 0; i < n; ++i) {
        std::string code, name;
        if (!(in >> code >> name)) {
            error = "地点记录不足或格式错误";
            return false;
        }
        if (map.find_exact(code) >= 0) {
            error = "地点编号重复: " + code;
            return false;
        }
        map.codes.push_back(code);
        map.names.push_back(name);
    }
    map.graph.reset(map.n);
    map.original_edges.reserve(static_cast<std::size_t>(m));
    for (long long i = 0; i < m; ++i) {
        std::string a, b;
        long long w = 0;
        if (!(in >> a >> b >> w)) {
            error = "道路记录不足或格式错误";
            return false;
        }
        int u = map.find_exact(a), v = map.find_exact(b);
        if (u < 0 || v < 0) {
            error = "道路端点使用了无效地点编号: " + a + " - " + b;
            return false;
        }
        if (u == v) {
            error = "道路两端不能是同一地点: " + a;
            return false;
        }
        if (w <= 0) {
            error = "道路距离必须为正整数: " + a + " - " + b;
            return false;
        }
        if (map.graph.has_edge(static_cast<std::size_t>(u), static_cast<std::size_t>(v))) {
            error = "重复的道路记录: " + a + " - " + b;
            return false;
        }
        map.graph.add_edge(static_cast<std::size_t>(u), static_cast<std::size_t>(v),
                           static_cast<int>(w), true);
        map.original_edges.push_back(MapData::Edge{u, v, static_cast<int>(w)});
    }
    return true;
}

struct PathResult {
    bool found = false;
    bool invalid = false;
    vector<int> path;
    long long distance = 0;
};

static long long path_distance(const MapData& map, const vector<int>& path) {
    long long d = 0;
    for (std::size_t i = 0; i + 1 < path.size(); ++i)
        d += map.graph.weight(static_cast<std::size_t>(path[i]), static_cast<std::size_t>(path[i + 1]));
    return d;
}

static vector<int> rebuild_path(const vector<int>& prev, int s, int t) {
    vector<int> path;
    for (int cur = t; cur != -1; cur = prev[static_cast<std::size_t>(cur)]) {
        path.push_back(cur);
        if (cur == s) break;
    }
    // 反转
    for (std::size_t i = 0; i < path.size() / 2; ++i) std::swap(path[i], path[path.size() - 1 - i]);
    return path;
}

// BFS：最少路段；邻接点按编号下标升序访问，结果确定
static PathResult bfs_path(const MapData& map, int s, int t) {
    PathResult res;
    const std::size_t n = map.n;
    if (s == t) {
        res.found = true;
        res.path.push_back(s);
        return res;
    }
    vector<int> prev(n, -1);
    vector<char> visited(n, 0);
    queue<int> q;
    visited[static_cast<std::size_t>(s)] = 1;
    q.push(s);
    while (!q.empty()) {
        int u = q.front();
        q.pop();
        if (u == t) break;
        for (std::size_t v = 0; v < n; ++v) {
            if (!map.graph.has_edge(static_cast<std::size_t>(u), v) || visited[v]) continue;
            visited[v] = 1;
            prev[v] = u;
            if (static_cast<int>(v) == t) {
                while (!q.empty()) q.pop();
                break;
            }
            q.push(static_cast<int>(v));
        }
    }
    if (!visited[static_cast<std::size_t>(t)]) return res;
    res.found = true;
    res.path = rebuild_path(prev, s, t);
    res.distance = path_distance(map, res.path);
    return res;
}

// Dijkstra（邻接矩阵）：O(n^2)
static PathResult dijkstra_path(const MapData& map, int s, int t) {
    PathResult res;
    const std::size_t n = map.n;
    const long long INF = LLONG_MAX / 4;
    vector<long long> dist(n, INF);
    vector<int> prev(n, -1);
    vector<char> used(n, 0);
    dist[static_cast<std::size_t>(s)] = 0;

    for (std::size_t iter = 0; iter < n; ++iter) {
        int u = -1;
        for (std::size_t v = 0; v < n; ++v) {
            if (used[v] || dist[v] == INF) continue;
            if (u == -1 || dist[v] < dist[static_cast<std::size_t>(u)]) u = static_cast<int>(v);
        }
        if (u == -1) break;
        used[static_cast<std::size_t>(u)] = 1;
        if (u == t) break;
        for (std::size_t v = 0; v < n; ++v) {
            if (used[v] || !map.graph.has_edge(static_cast<std::size_t>(u), v)) continue;
            long long nd = dist[static_cast<std::size_t>(u)] +
                           map.graph.weight(static_cast<std::size_t>(u), v);
            if (nd < dist[v]) {
                dist[v] = nd;
                prev[v] = u;
            }
        }
    }
    if (dist[static_cast<std::size_t>(t)] == INF) return res;
    res.found = true;
    res.path = rebuild_path(prev, s, t);
    res.distance = dist[static_cast<std::size_t>(t)];
    return res;
}

static void print_invalid(const std::string& token) {
    std::cout << "错误：无效的地点编号 " << token << "\n";
}

static void print_path_result(const MapData& map, const PathResult& r, int s, int t) {
    if (!r.found) {
        std::cout << "不可达：从 " << map.codes[static_cast<std::size_t>(s)] << ' '
                  << map.names[static_cast<std::size_t>(s)] << " 到 "
                  << map.codes[static_cast<std::size_t>(t)] << ' '
                  << map.names[static_cast<std::size_t>(t)] << " 没有可行路线\n";
        return;
    }
    std::cout << "路线: ";
    for (std::size_t i = 0; i < r.path.size(); ++i) {
        if (i) std::cout << " -> ";
        int v = r.path[i];
        std::cout << map.codes[static_cast<std::size_t>(v)] << ' '
                  << map.names[static_cast<std::size_t>(v)];
    }
    std::cout << "\n路段数: " << (r.path.size() - 1) << "\n";
    std::cout << "总距离: " << r.distance << " 米\n";
}

// 执行一条命令；返回 false 表示退出
static bool execute_line(const std::string& line, MapData& map) {
    std::istringstream iss(line);
    std::string cmd;
    if (!(iss >> cmd)) return true;           // 空行
    if (cmd[0] == '#') return true;           // 注释
    for (char& c : cmd) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));

    if (cmd == "quit" || cmd == "exit" || cmd == ":q") return false;
    if (cmd == "help" || cmd == "?") {
        std::cout << "可用命令:\n"
                  << "  bfs <起点> <终点>               最少路段\n"
                  << "  distance <起点> <终点> [经停点]  最短距离（可带经停点）\n"
                  << "  close <u> <v>                   关闭双向道路\n"
                  << "  open <u> <v>                    恢复双向道路\n"
                  << "  help                            显示帮助\n"
                  << "  quit                            退出\n";
        return true;
    }

    if (cmd == "bfs" || cmd == "distance") {
        std::string s_tok, t_tok, via_tok;
        if (!(iss >> s_tok >> t_tok)) {
            std::cout << "错误：命令 " << cmd << " 需要起点和终点\n";
            return true;
        }
        bool has_via = static_cast<bool>(iss >> via_tok);
        int s = map.find_node(s_tok), t = map.find_node(t_tok);
        if (s < 0) { print_invalid(s_tok); return true; }
        if (t < 0) { print_invalid(t_tok); return true; }
        if (cmd == "bfs") {
            if (has_via) { std::cout << "错误：bfs 不接受经停点\n"; return true; }
            PathResult r = bfs_path(map, s, t);
            std::cout << "[BFS] ";
            print_path_result(map, r, s, t);
            return true;
        }
        if (!has_via) {
            PathResult r = dijkstra_path(map, s, t);
            std::cout << "[Dijkstra] ";
            print_path_result(map, r, s, t);
            return true;
        }
        int via = map.find_node(via_tok);
        if (via < 0) { print_invalid(via_tok); return true; }
        PathResult a = dijkstra_path(map, s, via);
        PathResult b = dijkstra_path(map, via, t);
        std::cout << "[Dijkstra 经停 " << map.codes[static_cast<std::size_t>(via)] << " "
                  << map.names[static_cast<std::size_t>(via)] << "] ";
        if (!a.found || !b.found) {
            PathResult bad;
            bad.found = false;
            print_path_result(map, bad, s, t);
            return true;
        }
        PathResult joined;
        joined.found = true;
        joined.path = a.path;
        for (std::size_t i = 1; i < b.path.size(); ++i) joined.path.push_back(b.path[i]);
        joined.distance = a.distance + b.distance;
        print_path_result(map, joined, s, t);
        return true;
    }

    if (cmd == "close" || cmd == "open") {
        std::string a_tok, b_tok;
        if (!(iss >> a_tok >> b_tok)) {
            std::cout << "错误：命令 " << cmd << " 需要道路两个端点\n";
            return true;
        }
        int u = map.find_node(a_tok), v = map.find_node(b_tok);
        if (u < 0) { print_invalid(a_tok); return true; }
        if (v < 0) { print_invalid(b_tok); return true; }
        int ei = map.find_edge(u, v);
        if (ei < 0) {
            std::cout << "错误：不存在道路 " << map.codes[static_cast<std::size_t>(u)] << "-"
                      << map.codes[static_cast<std::size_t>(v)] << "\n";
            return true;
        }
        const MapData::Edge& e = map.original_edges[static_cast<std::size_t>(ei)];
        std::size_t uu = static_cast<std::size_t>(e.u), vv = static_cast<std::size_t>(e.v);
        bool open_now = map.graph.has_edge(uu, vv);
        if (cmd == "close") {
            if (!open_now) {
                std::cout << "提示：道路 " << map.codes[uu] << "-" << map.codes[vv] << " 已经关闭\n";
            } else {
                map.graph.remove_edge(uu, vv);
                std::cout << "已封闭道路 " << map.codes[uu] << "-" << map.codes[vv]
                          << "（原距离 " << e.w << " 米）\n";
            }
        } else {
            if (open_now) {
                std::cout << "提示：道路 " << map.codes[uu] << "-" << map.codes[vv] << " 当前已通行\n";
            } else {
                map.graph.add_edge(uu, vv, e.w, true);
                std::cout << "已恢复道路 " << map.codes[uu] << "-" << map.codes[vv]
                          << "（距离 " << e.w << " 米）\n";
            }
        }
        return true;
    }

    std::cout << "错误：未知命令 '" << cmd << "'（输入 help 查看帮助）\n";
    return true;
}

static void run_demo(MapData& map) {
    const char* cmds[] = {
        "bfs 01 08",
        "distance 01 08",
        "distance 01 08 02",
        "close 09 30",
        "distance 01 08",
        "distance 08 01",
        "bfs 01 08",
        "open 09 30",
        "distance 01 08",
        "distance 02 02",
        "distance 99 08",
        "distance 01 08 99"
    };
    std::cout << "\n=== 内置演示（主地图）===\n";
    for (const char* c : cmds) {
        std::cout << "\n> " << c << "\n";
        execute_line(c, map);
    }

    std::string unreachable_path = "exp/exp3/data/campus_map_unreachable.txt";
    std::ifstream probe(unreachable_path);
    if (!probe) {
        std::cout << "\n（未找到 " << unreachable_path << "，跳过不可达测试地图）\n";
        return;
    }
    probe.close();
    MapData umap;
    std::string err;
    if (!load_map(unreachable_path, umap, err)) {
        std::cout << "\n不可达测试地图加载失败: " << err << "\n";
        return;
    }
    std::cout << "\n=== 内置演示（不可达测试地图 " << unreachable_path << "）===\n";
    std::cout << "\n> bfs 01 15\n";
    execute_line("bfs 01 15", umap);
    std::cout << "\n> distance 01 15\n";
    execute_line("distance 01 15", umap);
}

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    std::string map_path = "exp/exp3/data/campus_map.txt";
    std::string script_path;
    bool demo = (argc == 1);
    bool run_script = false;
    bool interactive = (argc == 1);

    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--map" && i + 1 < argc) {
            map_path = argv[++i];
        } else if (a == "--script" && i + 1 < argc) {
            script_path = argv[++i];
            run_script = true;
            demo = false;
            interactive = false;
        } else if (a == "--demo") {
            demo = true;
            interactive = false;
        } else if (a == "--no-demo") {
            demo = false;
            interactive = true;
        } else if (a == "--interactive") {
            interactive = true;
        } else if (a == "--help" || a == "-h") {
            std::cout << "用法:\n"
                      << "  exp3 [--map <file>] [--demo | --interactive | --script <file>]\n";
            return 0;
        } else if (!a.empty() && a[0] != '-') {
            map_path = a;
        } else {
            std::cerr << "未知参数: " << a << "\n";
            return 1;
        }
    }
    if (!demo && !run_script && !interactive) interactive = true;

    MapData map;
    std::string err;
    if (!load_map(map_path, map, err)) {
        std::cerr << "加载地图失败: " << err << "\n";
        return 1;
    }
    std::cout << "已加载地图: " << map_path << "（" << map.n << " 个地点，"
              << map.original_edges.size() << " 条双向道路）\n";

    if (demo) run_demo(map);

    if (run_script) {
        std::ifstream in(script_path);
        if (!in) {
            std::cerr << "无法打开命令文件: " << script_path << "\n";
            return 1;
        }
        std::string line;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            std::cout << "> " << line << "\n";
            if (!execute_line(line, map)) break;
        }
    }

    if (interactive) {
        std::cout << "\n=== 交互模式（输入 help 查看命令，quit 退出）===\n";
        std::string line;
        for (;;) {
            std::cout << "> " << std::flush;
            if (!std::getline(std::cin, line)) break;
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (!execute_line(line, map)) break;
        }
    }
    return 0;
}
