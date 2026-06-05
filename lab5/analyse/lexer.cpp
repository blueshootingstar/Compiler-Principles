#include "lexer.h"

#include <cctype>
#include <sstream>
#include <string>

using namespace std;

static Token makeToken(const string& type, const string& lexeme, int line, int column) {
    Token token;
    token.type = type;
    token.lexeme = lexeme;
    token.line = line;
    token.column = column;
    return token;
}

static string locationText(int line, int column) {
    stringstream ss;
    ss << "第 " << line << " 行第 " << column << " 列";
    return ss.str();
}

LexResult lexInput(const string& input) {
    LexResult result;
    size_t i = 0;
    int line = 1;
    int column = 1;

    while (i < input.size()) {
        unsigned char ch = static_cast<unsigned char>(input[i]);

        if (ch == '\r') {
            ++i;
            continue;
        }
        if (ch == '\n') {
            ++i;
            ++line;
            column = 1;
            continue;
        }
        if (isspace(ch)) {
            ++i;
            ++column;
            continue;
        }

        int startColumn = column;

        if (isalpha(ch)) {
            string ident;
            while (i < input.size()) {
                unsigned char c = static_cast<unsigned char>(input[i]);
                if (!isalnum(c)) {
                    break;
                }
                ident.push_back(static_cast<char>(tolower(c)));
                ++i;
                ++column;
            }
            result.tokens.push_back(makeToken("ident", ident, line, startColumn));
            continue;
        }

        if (isdigit(ch)) {
            string number;
            while (i < input.size() && isdigit(static_cast<unsigned char>(input[i]))) {
                number.push_back(input[i]);
                ++i;
                ++column;
            }
            result.tokens.push_back(makeToken("number", number, line, startColumn));
            continue;
        }

        switch (input[i]) {
        case '+':
            result.tokens.push_back(makeToken("plus", "+", line, startColumn));
            ++i;
            ++column;
            break;
        case '-':
            result.tokens.push_back(makeToken("minus", "-", line, startColumn));
            ++i;
            ++column;
            break;
        case '*':
            result.tokens.push_back(makeToken("times", "*", line, startColumn));
            ++i;
            ++column;
            break;
        case '/':
            result.tokens.push_back(makeToken("slash", "/", line, startColumn));
            ++i;
            ++column;
            break;
        case '(':
            result.tokens.push_back(makeToken("lparen", "(", line, startColumn));
            ++i;
            ++column;
            break;
        case ')':
            result.tokens.push_back(makeToken("rparen", ")", line, startColumn));
            ++i;
            ++column;
            break;
        default:
            result.ok = false;
            result.error = "词法错误：" + locationText(line, startColumn) + "，非法字符 '" + string(1, input[i]) + "'。";
            return result;
        }
    }

    result.tokens.push_back(makeToken("$", "$", line, column));
    return result;
}
