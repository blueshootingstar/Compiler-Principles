#include <iostream>
#include <fstream>
#include <string>
#include <cctype>
#include <vector>
#include <unordered_map>
#include <stdexcept>

using namespace std;

struct Token {
    string type;
    string value;
};

vector<Token> tokens;
size_t token_index = 0;

void parse();
double expression();
double term();
double factor();

// 词法分析函数
void lexical_analysis(const string& filename) {
    cout << filename << " " << endl; 
    ifstream fin(filename);

    if (!fin.is_open()) {
        cout << "(无法打开文件)" << endl;
        return;
    }

    tokens.clear();
    char ch;

    while (fin.get(ch)) {
        if (isspace(ch)) {
            continue;
        }

        // 处理标识符（以字母开头）
        if (isalpha(ch)) {
            string phrase = "";
            phrase += tolower(ch);
            // 使用 peek() 窥探下一个字符，如果是字母或数字则继续读
            while (fin.peek() != EOF && isalnum(fin.peek())) {
                fin.get(ch);
                phrase += tolower(ch);
            }
            tokens.push_back({ "ident", phrase });
        }
        // 处理常数
        else if (isdigit(ch)) {
            string num = "";
            num += ch;
            // 使用 peek() 窥探下一个字符，如果是数字则继续读
            while (fin.peek() != EOF && isdigit(fin.peek())) {
                fin.get(ch);
                num += ch;
            }
            tokens.push_back({ "number", num });
        }
        // 处理其余符号
        else {
            switch (ch) {
            case '+': tokens.push_back({ "plus", "+" }); break;
            case '-': tokens.push_back({ "minus", "-" }); break;
            case '*': tokens.push_back({ "times", "*" }); break;
            case '/': tokens.push_back({ "slash", "/" }); break;
            case '(': tokens.push_back({ "lparen", "(" }); break;
            case ')': tokens.push_back({ "rparen", ")" }); break;
            case ':':
                if (fin.peek() == '=') {
                    fin.get(ch); // 消费掉 '='
                    tokens.push_back({ "becomes", ":=" });
                }
                else {
                    tokens.push_back({ "error", ":" });
                }
                break;
            default:
                // 忽略或记录其他未知字符
                break;
            }
        }
    }
    fin.close();
    parse(); // 词法分析顺利结束后，进入语法分析
}

// 语法分析入口
void parse() {
    try {
        token_index = 0;
        double res = expression();
        if (token_index < tokens.size()) {
            throw runtime_error("语法错误：存在多余的符号");
        }
        cout << "语法正确，结果为: " << res << endl;
    }
    catch (const exception& e) {
        cout << "语法错误: " << e.what() << endl;
    }
}

// <表达式> ::= [+|-]<项>{<加法运算符> <项>}
double expression() {
    double pn = 1.0;
    if (token_index < tokens.size() && (tokens[token_index].type == "plus" || tokens[token_index].type == "minus")) {
        if (tokens[token_index].type == "minus") pn = -1.0;
        token_index++;
    }
    double temp1 = term() * pn;
    while (token_index < tokens.size() && (tokens[token_index].type == "plus" || tokens[token_index].type == "minus")) {
        string type = tokens[token_index++].type;
        double temp2 = term();
        if (type == "plus") temp1 += temp2;
        else temp1 -= temp2;
    }
    return temp1;
}

// <项> ::= <因子>{<乘法运算符> <因子>}
double term() {
    double temp1 = factor();
    while (token_index < tokens.size() && (tokens[token_index].type == "times" || tokens[token_index].type == "slash")) {
        string type = tokens[token_index++].type;
        double temp2 = factor();
        if (type == "times") temp1 *= temp2;
        else {
            if (temp2 == 0) throw runtime_error("除数不能为0");
            temp1 /= temp2;
        }
    }
    return temp1;
}

// <因子> ::= <标识符>|<无符号整数>| ‘(’<表达式>‘)’
double factor() {
    if (token_index >= tokens.size()) throw runtime_error("意外的结束");

    if (tokens[token_index].type == "ident") {
        throw runtime_error("算术表达式含有变量，无法计算");
    }
    else if (tokens[token_index].type == "number") {
        return stod(tokens[token_index++].value);
    }
    else if (tokens[token_index].type == "lparen") {
        token_index++;
        double res = expression();
        if (token_index < tokens.size() && tokens[token_index].type == "rparen") {
            token_index++;
            return res;
        }
        throw runtime_error("括号不匹配");
    }
    throw runtime_error("非法的因子格式");
}

int main() {
    string filename = "input.txt";
    lexical_analysis(filename);
    return 0;
}