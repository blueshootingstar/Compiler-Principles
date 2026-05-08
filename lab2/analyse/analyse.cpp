#include <iostream>
#include <fstream>
#include <string>
#include <cctype>
#include <unordered_map>

using namespace std;

// 定义关键字
unordered_map<string, string> keywords = {
    {"const", "constsym"}, {"var", "varsym"}, {"procedure", "proceduresym"},
    {"begin", "beginsym"}, {"end", "endsym"}, {"odd", "oddsym"},
    {"if", "ifsym"}, {"then", "thensym"}, {"call", "callsym"},
    {"while", "whilesym"}, {"do", "dosym"}, {"read", "readsym"}, {"write", "writesym"}
};

// 词法分析主函数
void analyze(const string& input, const string& output) {
    ifstream fin(input);
    ofstream fout(output);

    if (!fin.is_open()) {
        cerr << "无法打开输入文件 " << input << endl;
        return;
    }

    char ch;
    fin.get(ch);

    while (!fin.eof()) {
        // 忽略空白字符
        if (isspace(ch)) {
            fin.get(ch);
            continue;
        }

        // 处理标识符和关键字 (以字母开头)
        if (isalpha(ch)) {
            string phrase = "";
            while (isalnum(ch)) {
                phrase += tolower(ch);
                fin.get(ch);
            }
            // 如果在关键字中找到
            if (keywords.find(phrase) != keywords.end()) {
                fout << "(" << keywords[phrase] << ", " << phrase << ")\n";
            }
            else {
                fout << "(ident, " << phrase << ")\n";
            }
        }
        // 处理常数
        else if (isdigit(ch)) {
            string num = "";
            while (isdigit(ch)) {
                num += ch;
                fin.get(ch);
            }
            fout << "(number, " << num << ")\n";
        }
        // 处理其余符号（运算符和界符）
        else {
            switch (ch) {
            case '+': fout << "(plus, +)\n"; fin.get(ch); break;
            case '-': fout << "(minus, -)\n"; fin.get(ch); break;
            case '*': fout << "(times, *)\n"; fin.get(ch); break;
            case '/': fout << "(slash, /)\n"; fin.get(ch); break;
            case '=': fout << "(eql, =)\n"; fin.get(ch); break;
            case '#': fout << "(neq, #)\n"; fin.get(ch); break;
            case '(': fout << "(lparen, ()\n"; fin.get(ch); break;
            case ')': fout << "(rparen, ))\n"; fin.get(ch); break;
            case ',': fout << "(comma, ,)\n"; fin.get(ch); break;
            case ';': fout << "(semicolon, ;)\n"; fin.get(ch); break;
            case '.': fout << "(period, .)\n"; fin.get(ch); break;

                // 处理 赋值
            case ':':
                fin.get(ch);
                if (ch == '=') {
                    fout << "(becomes, :=)\n";
                    fin.get(ch);
                }
                // 单独的冒号非法
                else {
                    fout << "(error, :)\n"; 
                }
                break;
                // 处理 小于和小于等于
            case '<':
                fin.get(ch);
                if (ch == '=') {
                    fout << "(leq, <=)\n"; fin.get(ch);
                }
                else {
                    fout << "(lss, <)\n";
                }
                break;
                // 处理 大于等于
            case '>':
                fin.get(ch);
                if (ch == '=') {
                    fout << "(geq, >=)\n"; fin.get(ch);
                }
                else {
                    fout << "(gtr, >)\n";
                }
                break;

                // 处理非法字符
            default:
                fout << "(error, " << ch << ")\n";
                fin.get(ch);
                break;
            }
        }
    }

    fin.close();
    fout.close();
    cout << "词法分析完成，结果已保存至 " << output << endl;
}

int main() {
    string input = "input.txt";
    string output = "output.txt";

    analyze(input, output);

    return 0;
}
