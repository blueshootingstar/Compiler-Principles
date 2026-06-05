#ifndef PL0_LAB5_LEXER_H
#define PL0_LAB5_LEXER_H

#include <string>
#include <vector>

struct Token {
    std::string type;
    std::string lexeme;
    int line;
    int column;
};

struct LexResult {
    bool ok;
    std::vector<Token> tokens;
    std::string error;

    LexResult() : ok(true) {}
};

LexResult lexInput(const std::string& input);

#endif
