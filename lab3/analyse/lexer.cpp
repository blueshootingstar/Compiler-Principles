#include "lexer.h"

#include <cctype>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

using namespace std;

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

static string toLowerAscii(const string& text) {
    string lowered = text;
    for (size_t i = 0; i < lowered.size(); ++i) {
        lowered[i] = static_cast<char>(tolower(static_cast<unsigned char>(lowered[i])));
    }
    return lowered;
}

static unordered_map<string, string> keywordMap() {
    unordered_map<string, string> keywords;
    keywords["const"] = "constsym";
    keywords["var"] = "varsym";
    keywords["procedure"] = "proceduresym";
    keywords["begin"] = "beginsym";
    keywords["end"] = "endsym";
    keywords["odd"] = "oddsym";
    keywords["if"] = "ifsym";
    keywords["then"] = "thensym";
    keywords["call"] = "callsym";
    keywords["while"] = "whilesym";
    keywords["do"] = "dosym";
    keywords["read"] = "readsym";
    keywords["write"] = "writesym";
    return keywords;
}

static unordered_set<string> knownTokenTypes() {
    const char* names[] = {
        "constsym", "varsym", "proceduresym", "beginsym", "endsym",
        "oddsym", "ifsym", "thensym", "callsym", "whilesym", "dosym",
        "readsym", "writesym", "ident", "number", "plus", "minus",
        "times", "slash", "eql", "neq", "lss", "leq", "gtr", "geq",
        "becomes", "lparen", "rparen", "comma", "semicolon", "period",
        "lbracket", "rbracket", "error"
    };
    return unordered_set<string>(names, names + sizeof(names) / sizeof(names[0]));
}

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

static LexResult lexSource(const string& source) {
    LexResult result;
    unordered_map<string, string> keywords = keywordMap();
    size_t i = 0;
    int line = 1;
    int column = 1;

    while (i < source.size()) {
        unsigned char ch = static_cast<unsigned char>(source[i]);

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
            string word;
            while (i < source.size()) {
                unsigned char c = static_cast<unsigned char>(source[i]);
                if (!isalnum(c)) {
                    break;
                }
                word.push_back(static_cast<char>(tolower(c)));
                ++i;
                ++column;
            }
            unordered_map<string, string>::const_iterator found = keywords.find(word);
            result.tokens.push_back(makeToken(found == keywords.end() ? "ident" : found->second,
                                              word, line, startColumn));
            continue;
        }

        if (isdigit(ch)) {
            string number;
            while (i < source.size() && isdigit(static_cast<unsigned char>(source[i]))) {
                number.push_back(source[i]);
                ++i;
                ++column;
            }
            result.tokens.push_back(makeToken("number", number, line, startColumn));
            continue;
        }

        switch (source[i]) {
        case '+':
            result.tokens.push_back(makeToken("plus", "+", line, startColumn));
            ++i; ++column;
            break;
        case '-':
            result.tokens.push_back(makeToken("minus", "-", line, startColumn));
            ++i; ++column;
            break;
        case '*':
            result.tokens.push_back(makeToken("times", "*", line, startColumn));
            ++i; ++column;
            break;
        case '/':
            result.tokens.push_back(makeToken("slash", "/", line, startColumn));
            ++i; ++column;
            break;
        case '=':
            result.tokens.push_back(makeToken("eql", "=", line, startColumn));
            ++i; ++column;
            break;
        case '#':
            result.tokens.push_back(makeToken("neq", "#", line, startColumn));
            ++i; ++column;
            break;
        case '(':
            result.tokens.push_back(makeToken("lparen", "(", line, startColumn));
            ++i; ++column;
            break;
        case ')':
            result.tokens.push_back(makeToken("rparen", ")", line, startColumn));
            ++i; ++column;
            break;
        case '[':
            result.tokens.push_back(makeToken("lbracket", "[", line, startColumn));
            ++i; ++column;
            break;
        case ']':
            result.tokens.push_back(makeToken("rbracket", "]", line, startColumn));
            ++i; ++column;
            break;
        case ',':
            result.tokens.push_back(makeToken("comma", ",", line, startColumn));
            ++i; ++column;
            break;
        case ';':
            result.tokens.push_back(makeToken("semicolon", ";", line, startColumn));
            ++i; ++column;
            break;
        case '.':
            result.tokens.push_back(makeToken("period", ".", line, startColumn));
            ++i; ++column;
            break;
        case ':':
            if (i + 1 < source.size() && source[i + 1] == '=') {
                result.tokens.push_back(makeToken("becomes", ":=", line, startColumn));
                i += 2;
                column += 2;
            } else {
                result.ok = false;
                result.error = "词法错误：" + locationText(line, startColumn) + "，单独的 ':' 不是合法运算符，应使用 ':='。";
                return result;
            }
            break;
        case '<':
            if (i + 1 < source.size() && source[i + 1] == '=') {
                result.tokens.push_back(makeToken("leq", "<=", line, startColumn));
                i += 2;
                column += 2;
            } else {
                result.tokens.push_back(makeToken("lss", "<", line, startColumn));
                ++i; ++column;
            }
            break;
        case '>':
            if (i + 1 < source.size() && source[i + 1] == '=') {
                result.tokens.push_back(makeToken("geq", ">=", line, startColumn));
                i += 2;
                column += 2;
            } else {
                result.tokens.push_back(makeToken("gtr", ">", line, startColumn));
                ++i; ++column;
            }
            break;
        default:
            result.ok = false;
            result.error = "词法错误：" + locationText(line, startColumn) + "，非法字符 '" + string(1, source[i]) + "'。";
            return result;
        }
    }

    return result;
}

static vector<string> splitLines(const string& text) {
    vector<string> lines;
    string line;
    stringstream ss(text);
    while (getline(ss, line)) {
        if (!line.empty() && line[line.size() - 1] == '\r') {
            line.erase(line.size() - 1);
        }
        lines.push_back(line);
    }
    return lines;
}

static bool looksLikeTupleInput(const string& text) {
    vector<string> lines = splitLines(text);
    unordered_set<string> known = knownTokenTypes();
    bool sawTupleLine = false;
    bool allTupleShaped = true;
    int nonEmpty = 0;

    for (size_t i = 0; i < lines.size(); ++i) {
        string line = trim(lines[i]);
        if (line.empty()) {
            continue;
        }
        ++nonEmpty;
        if (line[0] != '(') {
            allTupleShaped = false;
            continue;
        }

        size_t pos = 1;
        while (pos < line.size() && (isalnum(static_cast<unsigned char>(line[pos])) || line[pos] == '_')) {
            ++pos;
        }
        string head = toLowerAscii(line.substr(1, pos - 1));
        if (known.find(head) != known.end()) {
            sawTupleLine = true;
        }
        if (line.find(',') == string::npos) {
            allTupleShaped = false;
        }
    }

    return sawTupleLine || (nonEmpty > 0 && allTupleShaped);
}

static LexResult parseTupleInput(const string& text) {
    LexResult result;
    vector<string> lines = splitLines(text);
    unordered_set<string> known = knownTokenTypes();

    for (size_t i = 0; i < lines.size(); ++i) {
        string line = trim(lines[i]);
        if (line.empty()) {
            continue;
        }
        int lineNumber = static_cast<int>(i + 1);
        if (line[0] != '(') {
            result.ok = false;
            result.error = "输入格式错误：第 " + to_string(lineNumber) + " 行应以 '(' 开始。";
            return result;
        }
        size_t comma = line.find(',');
        if (comma == string::npos) {
            result.ok = false;
            result.error = "输入格式错误：第 " + to_string(lineNumber) + " 行缺少逗号。";
            return result;
        }
        string type = toLowerAscii(trim(line.substr(1, comma - 1)));
        string valuePart = trim(line.substr(comma + 1));
        if (valuePart.empty() || valuePart[valuePart.size() - 1] != ')') {
            result.ok = false;
            result.error = "输入格式错误：第 " + to_string(lineNumber) + " 行缺少右括号。";
            return result;
        }
        string lexeme = trim(valuePart.substr(0, valuePart.size() - 1));

        if (known.find(type) == known.end()) {
            result.ok = false;
            result.error = "输入格式错误：第 " + to_string(lineNumber) + " 行存在未知单词种类 '" + type + "'。";
            return result;
        }
        if (type == "error") {
            result.ok = false;
            result.error = "词法错误：第 " + to_string(lineNumber) + " 行出现实验二输出的错误 token '" + lexeme + "'。";
            return result;
        }
        if (type == "ident") {
            lexeme = toLowerAscii(lexeme);
        }
        result.tokens.push_back(makeToken(type, lexeme, lineNumber, 1));
    }

    return result;
}

LexResult lexInput(const string& input) {
    return looksLikeTupleInput(input) ? parseTupleInput(input) : lexSource(input);
}
