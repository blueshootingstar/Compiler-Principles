#include "lexer.h"
#include "parser.h"

#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

using namespace std;

static string readAllText(const string& path, bool& ok) {
    ifstream fin(path.c_str(), ios::binary);
    if (!fin.is_open()) {
        ok = false;
        return "";
    }
    stringstream buffer;
    buffer << fin.rdbuf();
    ok = true;
    return buffer.str();
}

static string trim(const string& text) {
    size_t begin = 0;
    while (begin < text.size() && isspace(static_cast<unsigned char>(text[begin]))) {
        ++begin;
    }
    size_t end = text.size();
    while (end > begin && isspace(static_cast<unsigned char>(text[end - 1]))) {
        --end;
    }
    return text.substr(begin, end - begin);
}

int main(int argc, char* argv[]) {
    string inputPath = "input.txt";
    if (argc >= 2) {
        inputPath = argv[1];
    }

    bool readOk = false;
    string input = readAllText(inputPath, readOk);
    if (!readOk) {
        cerr << "无法打开输入文件 " << inputPath << "。" << endl;
        return 1;
    }
    if (trim(input).empty()) {
        cout << "输入格式错误：输入为空。" << endl;
        return 0;
    }

    LexResult lexed = lexInput(input);
    if (!lexed.ok) {
        cout << lexed.error << endl;
        return 0;
    }

    ParseResult parsed = analyseExpressionToQuadruples(lexed.tokens);
    if (!parsed.ok) {
        cout << parsed.error << endl;
        return 0;
    }

    cout << formatQuadruples(parsed.quads) << endl;
    return 0;
}
