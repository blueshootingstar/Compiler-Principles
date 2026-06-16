#include "parser.h"

#include <map>
#include <queue>
#include <set>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

struct Production {
    string lhs;
    vector<string> rhs;
};

struct Item {
    int production;
    int dot;

    bool operator<(const Item& other) const {
        if (production != other.production) {
            return production < other.production;
        }
        return dot < other.dot;
    }
};

enum ActionKind {
    ACTION_ERROR,
    ACTION_SHIFT,
    ACTION_REDUCE,
    ACTION_ACCEPT
};

struct Action {
    ActionKind kind;
    int value;

    Action() : kind(ACTION_ERROR), value(-1) {}
    Action(ActionKind k, int v) : kind(k), value(v) {}

    bool operator==(const Action& other) const {
        return kind == other.kind && value == other.value;
    }
};

struct ParseResult {
    bool ok;
    bool nonSyntaxFailure;
    string entry;
    size_t errorIndex;
    set<string> expected;
    string detail;
    string nonSyntaxMessage;

    ParseResult() : ok(false), nonSyntaxFailure(false), errorIndex(0) {}
};

struct Grammar {
    vector<Production> productions;
    set<string> nonterminals;
};

struct SlrTable {
    string start;
    vector<Production> productions;
    set<string> terminals;
    set<string> nonterminals;
    map<string, vector<int> > byLhs;
    vector<set<Item> > states;
    map<int, map<string, Action> > action;
    map<int, map<string, int> > goTo;
    vector<string> conflicts;
};

static string locationText(int line, int column) {
    stringstream ss;
    ss << "第 " << line << " 行第 " << column << " 列";
    return ss.str();
}

static string tokenName(const string& type) {
    static map<string, string> names;
    if (names.empty()) {
        names["$"] = "输入结束";
        names["constsym"] = "const";
        names["varsym"] = "var";
        names["proceduresym"] = "procedure";
        names["beginsym"] = "begin";
        names["endsym"] = "end";
        names["oddsym"] = "odd";
        names["ifsym"] = "if";
        names["thensym"] = "then";
        names["callsym"] = "call";
        names["whilesym"] = "while";
        names["dosym"] = "do";
        names["readsym"] = "read";
        names["writesym"] = "write";
        names["ident"] = "标识符";
        names["number"] = "无符号整数";
        names["plus"] = "+";
        names["minus"] = "-";
        names["times"] = "*";
        names["slash"] = "/";
        names["eql"] = "=";
        names["neq"] = "#";
        names["lss"] = "<";
        names["leq"] = "<=";
        names["gtr"] = ">";
        names["geq"] = ">=";
        names["becomes"] = ":=";
        names["lparen"] = "(";
        names["rparen"] = ")";
        names["lbracket"] = "[";
        names["rbracket"] = "]";
        names["comma"] = ",";
        names["semicolon"] = ";";
        names["period"] = ".";
    }
    map<string, string>::const_iterator found = names.find(type);
    return found == names.end() ? type : found->second;
}

static string joinExpected(const set<string>& expected) {
    if (expected.empty()) {
        return "无可用期望符号";
    }
    string text;
    int count = 0;
    for (set<string>::const_iterator it = expected.begin(); it != expected.end(); ++it) {
        if (count > 0) {
            text += "、";
        }
        text += tokenName(*it);
        ++count;
        if (count >= 12 && static_cast<size_t>(count) < expected.size()) {
            text += " 等";
            break;
        }
    }
    return text;
}

static string explainLikelyCause(const string& current, const set<string>& expected) {
    if (expected.find("rparen") != expected.end()) {
        return "可能缺少右括号，或括号内表达式没有正确结束。";
    }
    if (expected.find("rbracket") != expected.end()) {
        return "可能缺少数组下标的右方括号。";
    }
    if (expected.find("period") != expected.end()) {
        return "完整 PL/0 程序末尾需要句号 '.'。";
    }
    if (expected.find("semicolon") != expected.end()) {
        return "说明部分、过程说明或复合语句之间可能缺少分号。";
    }
    if (expected.find("thensym") != expected.end()) {
        return "if 条件表达式后需要 then。";
    }
    if (expected.find("dosym") != expected.end()) {
        return "while 条件表达式后需要 do。";
    }

    bool expectsOperand = expected.find("ident") != expected.end()
        || expected.find("number") != expected.end()
        || expected.find("lparen") != expected.end();
    bool currentIsOperator = current == "plus" || current == "minus" || current == "times"
        || current == "slash" || current == "eql" || current == "neq"
        || current == "lss" || current == "leq" || current == "gtr"
        || current == "geq";
    if (expectsOperand && currentIsOperator) {
        return "运算符附近缺少操作数。";
    }

    bool expectsRelation = expected.find("eql") != expected.end()
        || expected.find("neq") != expected.end()
        || expected.find("lss") != expected.end()
        || expected.find("leq") != expected.end()
        || expected.find("gtr") != expected.end()
        || expected.find("geq") != expected.end();
    if (expectsRelation) {
        return "条件表达式中应包含关系运算符，或使用 odd 表达式。";
    }

    return "当前符号与可接受的语法结构不匹配。";
}

static Grammar baseGrammar() {
    Grammar grammar;
    vector<Production>& p = grammar.productions;

    auto add = [&](const string& lhs, const vector<string>& rhs) {
        Production production;
        production.lhs = lhs;
        production.rhs = rhs;
        p.push_back(production);
        grammar.nonterminals.insert(lhs);
    };

    add("Program", vector<string>{"Block", "period"});
    add("Block", vector<string>{"ConstPart", "VarPart", "ProcPart", "Stmt"});
    add("ConstPart", vector<string>{"constsym", "ConstDefs", "semicolon"});
    add("ConstPart", vector<string>());
    add("ConstDefs", vector<string>{"ConstDef", "ConstDefMore"});
    add("ConstDefMore", vector<string>{"comma", "ConstDef", "ConstDefMore"});
    add("ConstDefMore", vector<string>());
    add("ConstDef", vector<string>{"ident", "eql", "number"});
    add("VarPart", vector<string>{"varsym", "IdentList", "semicolon"});
    add("VarPart", vector<string>());
    add("IdentList", vector<string>{"ident", "IdentMore"});
    add("IdentMore", vector<string>{"comma", "ident", "IdentMore"});
    add("IdentMore", vector<string>());
    add("ProcPart", vector<string>{"ProcDecl", "ProcPart"});
    add("ProcPart", vector<string>());
    add("ProcDecl", vector<string>{"proceduresym", "ident", "semicolon", "Block", "semicolon"});
    add("Stmt", vector<string>{"Assign"});
    add("Stmt", vector<string>{"IfStmt"});
    add("Stmt", vector<string>{"WhileStmt"});
    add("Stmt", vector<string>{"CallStmt"});
    add("Stmt", vector<string>{"CompoundStmt"});
    add("Stmt", vector<string>{"ReadStmt"});
    add("Stmt", vector<string>{"WriteStmt"});
    add("Stmt", vector<string>());
    add("Assign", vector<string>{"ident", "becomes", "Expr"});
    add("IfStmt", vector<string>{"ifsym", "Cond", "thensym", "Stmt"});
    add("WhileStmt", vector<string>{"whilesym", "Cond", "dosym", "Stmt"});
    add("CallStmt", vector<string>{"callsym", "ident"});
    add("CompoundStmt", vector<string>{"beginsym", "StmtList", "endsym"});
    add("StmtList", vector<string>{"Stmt", "StmtMore"});
    add("StmtMore", vector<string>{"semicolon", "Stmt", "StmtMore"});
    add("StmtMore", vector<string>());
    add("ReadStmt", vector<string>{"readsym", "lparen", "IdentList", "rparen"});
    add("WriteStmt", vector<string>{"writesym", "lparen", "ExprList", "rparen"});
    add("ExprList", vector<string>{"Expr", "ExprMore"});
    add("ExprMore", vector<string>{"comma", "Expr", "ExprMore"});
    add("ExprMore", vector<string>());
    add("OptExprList", vector<string>{"ExprList"});
    add("OptExprList", vector<string>());
    add("Cond", vector<string>{"oddsym", "Expr"});
    add("Cond", vector<string>{"Expr", "RelOp", "Expr"});
    add("RelOp", vector<string>{"eql"});
    add("RelOp", vector<string>{"neq"});
    add("RelOp", vector<string>{"lss"});
    add("RelOp", vector<string>{"leq"});
    add("RelOp", vector<string>{"gtr"});
    add("RelOp", vector<string>{"geq"});
    add("Expr", vector<string>{"Sign", "Term", "AddTail"});
    add("Expr", vector<string>{"Term", "AddTail"});
    add("Sign", vector<string>{"plus"});
    add("Sign", vector<string>{"minus"});
    add("AddTail", vector<string>{"AddOp", "Term", "AddTail"});
    add("AddTail", vector<string>());
    add("AddOp", vector<string>{"plus"});
    add("AddOp", vector<string>{"minus"});
    add("Term", vector<string>{"Factor", "MulTail"});
    add("MulTail", vector<string>{"MulOp", "Factor", "MulTail"});
    add("MulTail", vector<string>());
    add("MulOp", vector<string>{"times"});
    add("MulOp", vector<string>{"slash"});
    add("Factor", vector<string>{"ident", "Postfix"});
    add("Factor", vector<string>{"number"});
    add("Factor", vector<string>{"lparen", "Expr", "rparen"});
    add("Postfix", vector<string>{"lbracket", "Expr", "rbracket"});
    add("Postfix", vector<string>{"lparen", "OptExprList", "rparen"});
    add("Postfix", vector<string>());

    return grammar;
}

static set<string> allSymbols(const vector<Production>& productions) {
    set<string> symbols;
    for (size_t i = 0; i < productions.size(); ++i) {
        for (size_t j = 0; j < productions[i].rhs.size(); ++j) {
            symbols.insert(productions[i].rhs[j]);
        }
    }
    return symbols;
}

static void addAction(SlrTable& table, int state, const string& terminal, const Action& action) {
    map<string, Action>& row = table.action[state];
    map<string, Action>::const_iterator existing = row.find(terminal);
    if (existing != row.end() && !(existing->second == action)) {
        stringstream ss;
        ss << "state " << state << " on " << terminal << " has conflict";
        table.conflicts.push_back(ss.str());
        return;
    }
    row[terminal] = action;
}

static map<string, set<string> > computeFirst(const vector<Production>& productions,
                                              const set<string>& nonterminals,
                                              const set<string>& terminals,
                                              map<string, bool>& nullable) {
    map<string, set<string> > first;

    for (set<string>::const_iterator it = terminals.begin(); it != terminals.end(); ++it) {
        first[*it].insert(*it);
    }
    for (set<string>::const_iterator it = nonterminals.begin(); it != nonterminals.end(); ++it) {
        first[*it];
        nullable[*it] = false;
    }

    bool changed = true;
    while (changed) {
        changed = false;
        for (size_t i = 0; i < productions.size(); ++i) {
            const Production& p = productions[i];
            if (p.rhs.empty()) {
                if (!nullable[p.lhs]) {
                    nullable[p.lhs] = true;
                    changed = true;
                }
                continue;
            }

            bool allNullable = true;
            for (size_t j = 0; j < p.rhs.size(); ++j) {
                const string& symbol = p.rhs[j];
                size_t before = first[p.lhs].size();
                first[p.lhs].insert(first[symbol].begin(), first[symbol].end());
                if (first[p.lhs].size() != before) {
                    changed = true;
                }
                if (nonterminals.find(symbol) == nonterminals.end() || !nullable[symbol]) {
                    allNullable = false;
                    break;
                }
            }
            if (allNullable && !nullable[p.lhs]) {
                nullable[p.lhs] = true;
                changed = true;
            }
        }
    }

    return first;
}

static pair<set<string>, bool> firstOfSequence(const vector<string>& symbols,
                                               size_t begin,
                                               const set<string>& nonterminals,
                                               const map<string, set<string> >& first,
                                               const map<string, bool>& nullable) {
    set<string> result;
    bool canBeEmpty = true;

    for (size_t i = begin; i < symbols.size(); ++i) {
        const string& symbol = symbols[i];
        map<string, set<string> >::const_iterator firstIt = first.find(symbol);
        if (firstIt != first.end()) {
            result.insert(firstIt->second.begin(), firstIt->second.end());
        }
        if (nonterminals.find(symbol) == nonterminals.end()) {
            canBeEmpty = false;
            break;
        }
        map<string, bool>::const_iterator nullableIt = nullable.find(symbol);
        if (nullableIt == nullable.end() || !nullableIt->second) {
            canBeEmpty = false;
            break;
        }
    }

    return make_pair(result, canBeEmpty);
}

static map<string, set<string> > computeFollow(const vector<Production>& productions,
                                               const set<string>& nonterminals,
                                               const map<string, set<string> >& first,
                                               const map<string, bool>& nullable) {
    map<string, set<string> > follow;
    for (set<string>::const_iterator it = nonterminals.begin(); it != nonterminals.end(); ++it) {
        follow[*it];
    }
    follow["__Start"].insert("$");

    bool changed = true;
    while (changed) {
        changed = false;
        for (size_t i = 0; i < productions.size(); ++i) {
            const Production& p = productions[i];
            for (size_t j = 0; j < p.rhs.size(); ++j) {
                const string& symbol = p.rhs[j];
                if (nonterminals.find(symbol) == nonterminals.end()) {
                    continue;
                }
                pair<set<string>, bool> firstRest = firstOfSequence(p.rhs, j + 1, nonterminals, first, nullable);
                size_t before = follow[symbol].size();
                follow[symbol].insert(firstRest.first.begin(), firstRest.first.end());
                if (firstRest.second) {
                    follow[symbol].insert(follow[p.lhs].begin(), follow[p.lhs].end());
                }
                if (follow[symbol].size() != before) {
                    changed = true;
                }
            }
        }
    }

    return follow;
}

static set<Item> closureOf(const set<Item>& items,
                           const vector<Production>& productions,
                           const map<string, vector<int> >& byLhs,
                           const set<string>& nonterminals) {
    set<Item> closure = items;
    bool changed = true;

    while (changed) {
        changed = false;
        vector<Item> current(closure.begin(), closure.end());
        for (size_t i = 0; i < current.size(); ++i) {
            const Item& item = current[i];
            const Production& p = productions[item.production];
            if (item.dot >= static_cast<int>(p.rhs.size())) {
                continue;
            }
            const string& next = p.rhs[item.dot];
            if (nonterminals.find(next) == nonterminals.end()) {
                continue;
            }
            map<string, vector<int> >::const_iterator productionsForNext = byLhs.find(next);
            if (productionsForNext == byLhs.end()) {
                continue;
            }
            for (size_t j = 0; j < productionsForNext->second.size(); ++j) {
                Item added;
                added.production = productionsForNext->second[j];
                added.dot = 0;
                if (closure.insert(added).second) {
                    changed = true;
                }
            }
        }
    }

    return closure;
}

static set<Item> gotoOf(const set<Item>& state,
                        const string& symbol,
                        const vector<Production>& productions,
                        const map<string, vector<int> >& byLhs,
                        const set<string>& nonterminals) {
    set<Item> moved;
    for (set<Item>::const_iterator it = state.begin(); it != state.end(); ++it) {
        const Production& p = productions[it->production];
        if (it->dot < static_cast<int>(p.rhs.size()) && p.rhs[it->dot] == symbol) {
            Item next;
            next.production = it->production;
            next.dot = it->dot + 1;
            moved.insert(next);
        }
    }
    if (moved.empty()) {
        return moved;
    }
    return closureOf(moved, productions, byLhs, nonterminals);
}

static SlrTable buildSlrTable(const Grammar& base, const string& startSymbol) {
    SlrTable table;
    table.start = startSymbol;

    Production augmented;
    augmented.lhs = "__Start";
    augmented.rhs.push_back(startSymbol);
    table.productions.push_back(augmented);
    table.productions.insert(table.productions.end(), base.productions.begin(), base.productions.end());

    table.nonterminals = base.nonterminals;
    table.nonterminals.insert("__Start");

    for (size_t i = 0; i < table.productions.size(); ++i) {
        table.byLhs[table.productions[i].lhs].push_back(static_cast<int>(i));
    }

    set<string> symbols = allSymbols(table.productions);
    for (set<string>::const_iterator it = symbols.begin(); it != symbols.end(); ++it) {
        if (table.nonterminals.find(*it) == table.nonterminals.end()) {
            table.terminals.insert(*it);
        }
    }
    table.terminals.insert("$");

    map<string, bool> nullable;
    map<string, set<string> > first = computeFirst(table.productions, table.nonterminals, table.terminals, nullable);
    map<string, set<string> > follow = computeFollow(table.productions, table.nonterminals, first, nullable);

    set<Item> initialItems;
    Item startItem;
    startItem.production = 0;
    startItem.dot = 0;
    initialItems.insert(startItem);
    set<Item> initial = closureOf(initialItems, table.productions, table.byLhs, table.nonterminals);

    map<set<Item>, int> stateNumber;
    queue<set<Item> > pending;
    stateNumber[initial] = 0;
    table.states.push_back(initial);
    pending.push(initial);

    vector<string> grammarSymbols;
    for (set<string>::const_iterator it = symbols.begin(); it != symbols.end(); ++it) {
        grammarSymbols.push_back(*it);
    }

    while (!pending.empty()) {
        set<Item> state = pending.front();
        pending.pop();
        int stateId = stateNumber[state];

        for (size_t i = 0; i < grammarSymbols.size(); ++i) {
            const string& symbol = grammarSymbols[i];
            set<Item> next = gotoOf(state, symbol, table.productions, table.byLhs, table.nonterminals);
            if (next.empty()) {
                continue;
            }
            if (stateNumber.find(next) == stateNumber.end()) {
                int nextId = static_cast<int>(table.states.size());
                stateNumber[next] = nextId;
                table.states.push_back(next);
                pending.push(next);
            }
            int target = stateNumber[next];
            if (table.nonterminals.find(symbol) != table.nonterminals.end()) {
                table.goTo[stateId][symbol] = target;
            }
        }
    }

    for (size_t i = 0; i < table.states.size(); ++i) {
        const set<Item>& state = table.states[i];
        int stateId = static_cast<int>(i);
        for (set<Item>::const_iterator itemIt = state.begin(); itemIt != state.end(); ++itemIt) {
            const Production& p = table.productions[itemIt->production];
            if (itemIt->dot < static_cast<int>(p.rhs.size())) {
                const string& nextSymbol = p.rhs[itemIt->dot];
                if (table.terminals.find(nextSymbol) != table.terminals.end() && nextSymbol != "$") {
                    set<Item> targetState = gotoOf(state, nextSymbol, table.productions, table.byLhs, table.nonterminals);
                    map<set<Item>, int>::const_iterator target = stateNumber.find(targetState);
                    if (target != stateNumber.end()) {
                        addAction(table, stateId, nextSymbol, Action(ACTION_SHIFT, target->second));
                    }
                }
            } else if (itemIt->production == 0) {
                addAction(table, stateId, "$", Action(ACTION_ACCEPT, 0));
            } else {
                const set<string>& lookaheads = follow[p.lhs];
                for (set<string>::const_iterator look = lookaheads.begin(); look != lookaheads.end(); ++look) {
                    addAction(table, stateId, *look, Action(ACTION_REDUCE, itemIt->production));
                }
            }
        }
    }

    return table;
}

static ParseResult parseWithTable(const SlrTable& table, const vector<Token>& inputTokens) {
    ParseResult result;
    result.entry = table.start;

    vector<Token> tokens = inputTokens;
    Token endToken;
    endToken.type = "$";
    endToken.lexeme = "$";
    endToken.line = tokens.empty() ? 1 : tokens.back().line;
    endToken.column = tokens.empty() ? 1 : tokens.back().column + 1;
    tokens.push_back(endToken);

    vector<int> stack;
    stack.push_back(0);
    size_t position = 0;
    int steps = 0;
    const int maxSteps = 20000;

    while (steps++ < maxSteps) {
        int state = stack.back();
        string lookahead = tokens[position].type;

        map<int, map<string, Action> >::const_iterator rowIt = table.action.find(state);
        if (rowIt == table.action.end() || rowIt->second.find(lookahead) == rowIt->second.end()) {
            result.ok = false;
            result.errorIndex = position;
            if (rowIt != table.action.end()) {
                for (map<string, Action>::const_iterator it = rowIt->second.begin(); it != rowIt->second.end(); ++it) {
                    result.expected.insert(it->first);
                }
            }
            return result;
        }

        Action action = rowIt->second.find(lookahead)->second;
        if (action.kind == ACTION_SHIFT) {
            stack.push_back(action.value);
            ++position;
        } else if (action.kind == ACTION_REDUCE) {
            const Production& p = table.productions[action.value];
            for (size_t i = 0; i < p.rhs.size(); ++i) {
                if (!stack.empty()) {
                    stack.pop_back();
                }
            }
            if (stack.empty()) {
                result.ok = false;
                result.nonSyntaxFailure = true;
                result.errorIndex = position;
                result.nonSyntaxMessage = "文法错误：SLR(1) 分析表状态异常，归约时分析栈为空。";
                return result;
            }
            int stateAfterPop = stack.back();
            map<int, map<string, int> >::const_iterator gotoRow = table.goTo.find(stateAfterPop);
            if (gotoRow == table.goTo.end() || gotoRow->second.find(p.lhs) == gotoRow->second.end()) {
                result.ok = false;
                result.nonSyntaxFailure = true;
                result.errorIndex = position;
                result.nonSyntaxMessage = "文法错误：SLR(1) GOTO 表缺少归约后的状态。";
                return result;
            }
            stack.push_back(gotoRow->second.find(p.lhs)->second);
        } else if (action.kind == ACTION_ACCEPT) {
            result.ok = true;
            result.errorIndex = position;
            return result;
        } else {
            result.ok = false;
            result.nonSyntaxFailure = true;
            result.errorIndex = position;
            result.nonSyntaxMessage = "文法错误：SLR(1) ACTION 表存在无效动作。";
            return result;
        }
    }

    result.ok = false;
    result.nonSyntaxFailure = true;
    result.errorIndex = position;
    result.nonSyntaxMessage = "文法错误：SLR(1) 分析过程未能正常终止。";
    return result;
}

static string entryName(const string& entry) {
    if (entry == "Program") {
        return "完整程序";
    }
    if (entry == "Stmt") {
        return "语句";
    }
    if (entry == "Cond") {
        return "条件表达式";
    }
    if (entry == "Expr") {
        return "算术表达式";
    }
    return entry;
}

static bool isRelationToken(const string& type) {
    return type == "eql" || type == "neq" || type == "lss"
        || type == "leq" || type == "gtr" || type == "geq";
}

static string guessEntry(const vector<Token>& tokens) {
    if (tokens.empty()) {
        return "Expr";
    }

    const string& first = tokens[0].type;
    if (first == "constsym" || first == "varsym" || first == "proceduresym") {
        return "Program";
    }
    for (size_t i = 0; i < tokens.size(); ++i) {
        if (tokens[i].type == "period") {
            return "Program";
        }
    }

    if (first == "beginsym" || first == "ifsym" || first == "whilesym"
        || first == "callsym" || first == "readsym" || first == "writesym") {
        return "Stmt";
    }
    if (first == "ident" && tokens.size() >= 2 && tokens[1].type == "becomes") {
        return "Stmt";
    }

    if (first == "oddsym") {
        return "Cond";
    }
    for (size_t i = 0; i < tokens.size(); ++i) {
        if (isRelationToken(tokens[i].type)) {
            return "Cond";
        }
    }

    return "Expr";
}

static string formatSyntaxError(const ParseResult& failure, const vector<Token>& tokens) {
    size_t index = failure.errorIndex;
    Token current;
    if (index < tokens.size()) {
        current = tokens[index];
    } else if (!tokens.empty()) {
        current.type = "$";
        current.lexeme = "$";
        current.line = tokens.back().line;
        current.column = tokens.back().column + 1;
    } else {
        current.type = "$";
        current.lexeme = "$";
        current.line = 1;
        current.column = 1;
    }

    stringstream ss;
    ss << "语法错误：按 " << entryName(failure.entry) << " 分析时，在 "
       << locationText(current.line, current.column) << " 遇到 ";
    if (current.type == "$") {
        ss << "输入结束";
    } else {
        ss << "'" << current.lexeme << "'（" << tokenName(current.type) << "）";
    }
    ss << "，期望 " << joinExpected(failure.expected) << "。\n";

    if (!failure.detail.empty()) {
        ss << "错误原因：" << failure.detail;
    } else {
        ss << "错误原因：" << explainLikelyCause(current.type, failure.expected);
    }
    return ss.str();
}

string analyseTokens(const vector<Token>& tokens) {
    Grammar grammar = baseGrammar();
    vector<string> entries;
    entries.push_back("Program");
    entries.push_back("Stmt");
    entries.push_back("Cond");
    entries.push_back("Expr");

    vector<ParseResult> failures;

    for (size_t i = 0; i < entries.size(); ++i) {
        SlrTable table = buildSlrTable(grammar, entries[i]);
        if (!table.conflicts.empty()) {
            stringstream ss;
            ss << "文法错误：当前文法不是 SLR(1)，入口 " << entries[i] << " 存在冲突。";
            return ss.str();
        }
        ParseResult result = parseWithTable(table, tokens);
        if (result.ok) {
            return "语法正确";
        }
        if (result.nonSyntaxFailure) {
            return result.nonSyntaxMessage;
        }
        failures.push_back(result);
    }

    ParseResult bestFailure = failures[0];
    for (size_t i = 1; i < failures.size(); ++i) {
        if (failures[i].errorIndex > bestFailure.errorIndex) {
            bestFailure = failures[i];
        }
    }

    string guessed = guessEntry(tokens);
    for (size_t i = 0; i < failures.size(); ++i) {
        if (failures[i].entry == guessed && failures[i].errorIndex == bestFailure.errorIndex) {
            bestFailure = failures[i];
            break;
        }
    }

    return formatSyntaxError(bestFailure, tokens);
}
