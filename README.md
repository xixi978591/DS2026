# DS2026

算法与数据结构课程实验。四个 `exp` 在 `exp/` 下，用到的栈、队列、二叉树、堆、图、排序都在 `mystl/` 里。

## 编译

Windows 11，MinGW-w64 g++ 16.1.0，C++17。在根目录执行：

```bash
mkdir -p build
g++ -std=c++17 -O2 -Wall -Wextra -static -I. mystl/self_test.cpp -o build/self_test.exe
g++ -std=c++17 -O2 -Wall -Wextra -static -I. exp/exp1/main.cpp -o build/exp1.exe
g++ -std=c++17 -O2 -Wall -Wextra -static -I. exp/exp2/main.cpp -o build/exp2.exe
g++ -std=c++17 -O2 -Wall -Wextra -static -I. exp/exp3/main.cpp -o build/exp3.exe
g++ -std=c++17 -O2 -Wall -Wextra -static -I. exp/exp4/main.cpp -o build/exp4.exe
```

`-static` 是因为我电脑上 Git Bash 的 PATH 里有个旧的 `libstdc++-6.dll`，不加的话程序一用 `ifstream` 就崩。Linux 或 MSVC 可以不加。

## 数据

数据包没传，解压 `DS2026_学生示例数据.zip` 到根目录，让它里面的 `exp/` 和这里的合并就行：

- `exp/exp1/data/expressions.txt`
- `exp/exp2/data/`：`training_letters.txt`、`tiny_aaabbc.txt`、`avalon_frequencies.txt`
- `exp/exp3/data/`：`campus_map.txt`、`campus_map_unreachable.txt`
- `exp/exp4/data/`：`readings_demo.txt`、`benchmark/`、`external/`

## mystl

`mystl/` 里的头文件：

- `vector.h`、`list.h`、`stack.h`、`queue.h`、`bitmap.h`
- `binary_tree.h`、`binary_heap.h`（含 `priority_queue`）、`leftist_heap.h`
- `graph_matrix.h`
- `bst.h`、`avl.h`、`splay.h`、`rb_tree.h`、`b_tree.h`
- `hash_table.h`、`skip_list.h`

测试在 `mystl/self_test.cpp`，跑一下：

```bash
./build/self_test.exe
```

每个结构过一遍插入、查找、删除和几个性质检查，正常最后输出 `ALL PASSED`。

## 四个实验

**exp1 表达式计算器**（`exp/exp1/main.cpp`）：`mystl::stack` 开两个栈算中缀表达式，支持多位数、小数、空格、括号、`+ - * /`，也做了一元正负号。

```bash
./build/exp1.exe exp/exp1/data/expressions.txt
./build/exp1.exe
```

**exp2 Huffman 编解码**（`exp/exp2/main.cpp`）：只统计 A–Z 并转小写，用二叉树和完全二叉堆建树，码字和位串存在 bitmap 里，另记有效位数。

```bash
./build/exp2.exe
./build/exp2.exe exp/exp2/data/training_letters.txt "Dream!"
./build/exp2.exe --self exp/exp2/data/tiny_aaabbc.txt
./build/exp2.exe --freq exp/exp2/data/avalon_frequencies.txt "Dream!"
```

**exp3 校园导航**（`exp/exp3/main.cpp`）：32 个点、56 条路存邻接矩阵，队列 BFS 求最少路段，矩阵上 Dijkstra 求最短距离，带经停点和 `close`/`open`。

```bash
./build/exp3.exe --demo
./build/exp3.exe --map exp/exp3/data/campus_map.txt
```

交互里输入 `bfs 01 08`、`distance 01 08 02`、`close 09 30`、`open 09 30` 这类命令，`help` 能看全。

**exp4 排序**（`exp/exp4/main.cpp`）：在 `mystl::vector` 上写了希尔（增量 2^k−1）、快排、归并、堆排，外加直接插入对比；选做的外部排序也用优先队列写了。

```bash
./build/exp4.exe
./build/exp4.exe bench
./build/exp4.exe stats exp/exp4/data/benchmark/random_1000000.txt
./build/exp4.exe sort exp/exp4/data/readings_demo.txt build/sorted.txt
./build/exp4.exe external exp/exp4/data/external/arrival_1000000.txt 100000 build/out.txt
```

比较和搬移的计数规则写在 `exp4/main.cpp` 注释里：写入一条记录算 1 次搬移，交换算 3 次；计时不算读文件、复制和打印，每组跑 3 次取中位数。

四份报告在各自目录：`exp/expN/report.pdf`。
