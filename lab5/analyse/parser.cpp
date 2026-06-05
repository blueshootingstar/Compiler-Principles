#include "parser.h"

#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

namespace {

static string locationText(const Token& token) {
    stringstream ss;
    ss << "第 " << token.line << " 行第 " << token.column << " 列";
    return ss.str();
}

static string shownLexeme(const Token& token) {
    if (token.type == "$") {
        return "输入结束";
    }
    return "'" + token.lexeme + "'";
}

class ExpressionParser {
public:
    explicit ExpressionParser(const vector<Token>& sourceTokens)
        : tokens(sourceTokens), index(0), tempCounter(0) {
        fallback.type = "$";
        fallback.lexeme = "$";
        fallback.line = 1;
        fallback.column = 1;
    }

    void parse() {
        string place = expression();
        if (current().type != "$") {
            throw runtime_error("语法错误：" + locationText(current()) + "，存在多余符号 " + shownLexeme(current()) + "。");
        }

        // 保证每个合法表达式至少生成一个可观察的结果四元式。
        if (quads.empty()) {
            Quadruple q;
            q.op = "=";
            q.arg1 = place;
            q.arg2 = "-";
            q.result = newTemp();
            quads.push_back(q);
        }
    }

    const vector<Quadruple>& getQuads() const {
        return quads;
    }

private:
    const vector<Token>& tokens;
    size_t index;
    int tempCounter;
    vector<Quadruple> quads;
    Token fallback;

    const Token& current() const {
        if (index < tokens.size()) {
            return tokens[index];
        }
        return fallback;
    }

    bool match(const string& type) {
        if (current().type == type) {
            ++index;
            return true;
        }
        return false;
    }

    void expect(const string& type, const string& message) {
        if (!match(type)) {
            throw runtime_error("语法错误：" + locationText(current()) + "，" + message);
        }
    }

    string newTemp() {
        ++tempCounter;
        stringstream ss;
        ss << "t" << tempCounter;
        return ss.str();
    }

    string emit(const string& op, const string& arg1, const string& arg2) {
        string target = newTemp();
        Quadruple q;
        q.op = op;
        q.arg1 = arg1;
        q.arg2 = arg2;
        q.result = target;
        quads.push_back(q);
        return target;
    }

    string expression() {
        bool leadingMinus = false;
        if (match("plus")) {
            // 一元正号不改变语义值
        } else if (match("minus")) {
            leadingMinus = true;
        }

        string left = term();
        if (leadingMinus) {
            left = emit("-", "0", left);
        }

        while (current().type == "plus" || current().type == "minus") {
            string op = current().lexeme;
            ++index;
            string right = term();
            left = emit(op, left, right);
        }
        return left;
    }

    string term() {
        string left = factor();
        while (current().type == "times" || current().type == "slash") {
            string op = current().lexeme;
            ++index;
            string right = factor();
            left = emit(op, left, right);
        }
        return left;
    }

    string factor() {
        if (current().type == "ident" || current().type == "number") {
            string value = current().lexeme;
            ++index;
            return value;
        }
        if (match("lparen")) {
            string inner = expression();
            expect("rparen", "缺少右括号 ')'。");
            return inner;
        }

        throw runtime_error("语法错误：" + locationText(current()) + "，期望标识符、无符号整数或 '('，但遇到 " + shownLexeme(current()) + "。");
    }
};

} // namespace

ParseResult analyseExpressionToQuadruples(const vector<Token>& tokens) {
    ParseResult result;
    try {
        ExpressionParser parser(tokens);
        parser.parse();
        result.quads = parser.getQuads();
    } catch (const exception& ex) {
        result.ok = false;
        result.error = ex.what();
    }
    return result;
}

string formatQuadruples(const vector<Quadruple>& quads) {
    stringstream ss;
    for (size_t i = 0; i < quads.size(); ++i) {
        const Quadruple& q = quads[i];
        ss << "(" << q.op << ", " << q.arg1 << ", " << q.arg2 << ", " << q.result << ")";
        if (i + 1 < quads.size()) {
            ss << "\n";
        }
    }
    return ss.str();
}
