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
    string report;

    if (!readOk) {
        cerr << "无法打开输入文件 " << inputPath << "。" << endl;
        return 1;
    } else if (trim(input).empty()) {
        report = "输入格式错误：输入为空。";
    } else {
        LexResult lexed = lexInput(input);
        report = lexed.ok ? analyseTokens(lexed.tokens) : lexed.error;
    }

    cout << report << endl;
    return 0;
}
