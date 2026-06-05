#ifndef PL0_LAB5_PARSER_H
#define PL0_LAB5_PARSER_H

#include "lexer.h"

#include <string>
#include <vector>

struct Quadruple {
    std::string op;
    std::string arg1;
    std::string arg2;
    std::string result;
};

struct ParseResult {
    bool ok;
    std::vector<Quadruple> quads;
    std::string error;

    ParseResult() : ok(true) {}
};

ParseResult analyseExpressionToQuadruples(const std::vector<Token>& tokens);
std::string formatQuadruples(const std::vector<Quadruple>& quads);

#endif
