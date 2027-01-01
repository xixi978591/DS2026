// 实验一：中缀表达式计算器
// 双栈法：操作数栈 + 运算符栈；支持多位数、小数、空格、括号、二元 + - * / 以及一元正负号。
// 用法：
//   exp1                 运行内置演示样例，随后进入交互模式
//   exp1 <expr_file>     逐行读取表达式文件（如 exp/exp1/data/expressions.txt），逐行输出结果或错误
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <iomanip>
#include <cmath>
#include <cctype>
#include <cstdlib>
#include "mystl/stack.h"

using mystl::stack;

struct EvalResult {
    bool ok = false;
    double value = 0.0;
    std::string error;
};

static int precedence(char op) {
    if (op == '~') return 3;              // 一元负号
    if (op == '*' || op == '/') return 2;
    if (op == '+' || op == '-') return 1;
    return 0;
}

static bool is_right_assoc(char op) {
    return op == '~';
}

static std::string format_number(double v) {
    if (std::fabs(v) < 1e-12) v = 0.0;
    if (v == 0.0) v = 0.0;                 // 去掉 -0
    std::ostringstream out;
    out << std::setprecision(12) << v;
    return out.str();
}

static EvalResult evaluate(const std::string& expr) {
    EvalResult res;
    stack<double> values;
    stack<char> ops;

    auto fail = [&](const std::string& msg) -> EvalResult {
        EvalResult r;
        r.ok = false;
        r.error = msg;
        return r;
    };

    // 归约运算符栈顶一次
    auto apply_top = [&]() -> bool {
        if (ops.empty()) return false;
        char op = ops.top();
        ops.pop();
        if (op == '~') {
            if (values.empty()) {
                res.error = "缺操作数";
                return false;
            }
            double a = values.top();
            values.pop();
            values.push(-a);
            return true;
        }
        if (values.size() < 2) {
            res.error = "缺操作数";
            return false;
        }
        double b = values.top();
        values.pop();
        double a = values.top();
        values.pop();
        double out = 0.0;
        switch (op) {
            case '+': out = a + b; break;
            case '-': out = a - b; break;
            case '*': out = a * b; break;
            case '/':
                if (b == 0.0) {
                    res.error = "除零错误";
                    return false;
                }
                out = a / b;
                break;
            default:
                res.error = "非法运算符";
                return false;
        }
        values.push(out);
        return true;
    };

    // 当前运算符准备入栈前，按优先级与结合性归约
    auto push_operator = [&](char op) -> bool {
        while (!ops.empty() && ops.top() != '(') {
            char top = ops.top();
            int pt = precedence(top), pc = precedence(op);
            if (pt > pc || (pt == pc && !is_right_assoc(op))) {
                if (!apply_top()) return false;
            } else {
                break;
            }
        }
        ops.push(op);
        return true;
    };

    std::size_t i = 0, n = expr.size();
    bool expect_operand = true;
    bool any_token = false;

    while (i < n) {
        unsigned char uc = static_cast<unsigned char>(expr[i]);
        if (std::isspace(uc)) {
            ++i;
            continue;
        }
        char c = expr[i];

        if (std::isdigit(uc) || c == '.') {
            if (!expect_operand) return fail("缺运算符");
            std::size_t start = i;
            bool dot = false, has_digit = false;
            while (i < n && (std::isdigit(static_cast<unsigned char>(expr[i])) || expr[i] == '.')) {
                if (expr[i] == '.') {
                    if (dot) return fail("非法数字");
                    dot = true;
                } else {
                    has_digit = true;
                }
                ++i;
            }
            if (!has_digit) return fail("非法数字");
            std::string token = expr.substr(start, i - start);
            char* endptr = nullptr;
            double v = std::strtod(token.c_str(), &endptr);
            if (endptr == token.c_str()) return fail("非法数字");
            values.push(v);
            expect_operand = false;
            any_token = true;
            continue;
        }

        if (c == '(') {
            if (!expect_operand) return fail("缺运算符");
            ops.push('(');
            expect_operand = true;
            any_token = true;
            ++i;
            continue;
        }

        if (c == ')') {
            if (expect_operand) return fail("缺操作数");
            while (!ops.empty() && ops.top() != '(') {
                if (!apply_top()) return fail(res.error);
            }
            if (ops.empty()) return fail("括号不匹配");
            ops.pop();                    // 弹出 '('
            expect_operand = false;
            any_token = true;
            ++i;
            continue;
        }

        if (c == '+' || c == '-' || c == '*' || c == '/') {
            if (expect_operand) {
                if (c == '+') {
                    ++i;                  // 一元正号：不改变值
                    continue;
                }
                if (c == '-') {
                    if (!push_operator('~')) return fail(res.error);
                    ++i;
                    continue;
                }
                return fail("缺操作数");
            }
            if (!push_operator(c)) return fail(res.error);
            expect_operand = true;
            any_token = true;
            ++i;
            continue;
        }

        // 其它字符一律视为非法字符
        std::string bad;
        bad += c;
        return fail("非法字符 '" + bad + "'");
    }

    if (!any_token) return fail("空表达式");
    if (expect_operand) return fail("缺操作数");

    while (!ops.empty()) {
        if (ops.top() == '(') return fail("括号不匹配");
        if (!apply_top()) return fail(res.error);
    }
    if (values.size() != 1) return fail("缺运算符");

    res.ok = true;
    res.value = values.top();
    return res;
}

static void print_eval(std::ostream& out, const EvalResult& r) {
    if (r.ok) out << format_number(r.value) << "\n";
    else out << "错误：" << r.error << "\n";
}

int main(int argc, char** argv) {
    if (argc >= 2) {
        std::ifstream in(argv[1]);
        if (!in) {
            std::cerr << "无法打开表达式文件: " << argv[1] << "\n";
            return 1;
        }
        std::string line;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            print_eval(std::cout, evaluate(line));
        }
        return 0;
    }

    // 无参数：先演示任务书样例（含选做的一元负号），再进入交互模式
    const char* demo[] = {
        "2 + 3 * (4 - 1)",
        "8 / 4 / 2",
        "10.5 + 0.5",
        "1 / (2 - 2)",
        "(1 + 2",
        "3 +",
        "2 + a",
        "2 * -(3 + 4)"
    };
    std::cout << "=== 表达式计算器演示 ===\n";
    for (const char* e : demo) {
        EvalResult r = evaluate(e);
        std::cout << e << "  =>  ";
        if (r.ok) std::cout << format_number(r.value) << "\n";
        else std::cout << "错误：" << r.error << "\n";
    }

    std::cout << "\n=== 交互模式（每行一个表达式，输入 :quit 退出）===\n";
    std::string line;
    for (;;) {
        std::cout << "> " << std::flush;
        if (!std::getline(std::cin, line)) break;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line == ":quit" || line == ":q" || line == "quit") break;
        print_eval(std::cout, evaluate(line));
    }
    return 0;
}
