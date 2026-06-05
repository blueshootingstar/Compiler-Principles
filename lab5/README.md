# 实验五 PL/0 表达式中间代码生成

## 实验目的

- 在实验三“表达式语法分析”基础上增加语义处理。
- 对语法正确的 PL/0 算术表达式生成中间代码。
- 使用四元式序列表示翻译结果。

## 实现原理

### 1. 总体思路：语法制导翻译

本实验采用**语法制导翻译**技术：在递归下降语法分析的同时，同步执行语义动作，将识别到的语法结构翻译为四元式序列。

程序整体流程如下：

```text
输入文件 → 词法分析（Token 序列）→ 语法分析 + 语义动作 → 四元式序列 → 输出
```

与实验三的区别在于：实验三只判断“语法是否正确”，本实验在分析过程中**维护表达式的语义值**（此处用语义值所在的名字/临时变量表示），并在每次完成一个运算子结构时**生成一条四元式**。

### 2. 文法与翻译策略

PL/0 表达式部分文法（与实验三一致）：

```text
<表达式> ::= [+|-] <项> { (+|-) <项> }
<项>     ::= <因子> { (*|/) <因子> }
<因子>   ::= ident | number | '(' <表达式> ')'
```

翻译策略采用**自底向上生成、自顶向下分析**相结合的方式：

| 非终结符 | 语法职责 | 语义属性 | 语义动作 |
|----------|----------|----------|----------|
| 因子 | 识别原子操作数 | 返回 `place`（变量名或常数字面量） | 标识符/数字直接返回词素；括号内递归求 `expression()` 的 `place` |
| 项 | 处理 `*`、`/` | 返回运算结果的 `place` | 每遇到一个乘除运算符，对左右操作数 `emit(op, left, right)` |
| 表达式 | 处理 `+`、`-` 及一元正负号 | 返回运算结果的 `place` | 一元 `-` 翻译为 `0 - x`；每遇到一个加减运算符，生成四元式 |

**优先级与结合性**由文法层次自然保证：`*`、`/` 在 `term()` 中先于 `+`、`-`（在 `expression()` 中）被处理，同级运算符按从左到右顺序生成四元式。

### 3. 四元式格式

每条四元式形如 `(op, arg1, arg2, result)`：

- `op`：运算符（`+`、`-`、`*`、`/`、`=`）
- `arg1`、`arg2`：两个操作数；无第二操作数时用 `-` 占位
- `result`：存放运算结果的临时变量 `t1, t2, ...`

临时变量由 `newTemp()` 递增生成，保证中间结果有唯一名字，供后续四元式引用。

### 4. 翻译示例

输入：`a * (b + c)`

分析过程（简化）：

1. 进入括号，先处理 `b + c` → 生成 `(+, b, c, t1)`
2. 括号表达式语义值为 `t1`
3. 处理 `a * t1` → 生成 `(*, a, t1, t2)`

最终输出：

```text
(+, b, c, t1)
(*, a, t1, t2)
```

## 关键代码说明

### 1. 主程序入口（`main.cpp`）

主程序串联词法分析与语法/语义分析，并将四元式格式化输出：

```cpp
LexResult lexed = lexInput(input);
ParseResult parsed = analyseExpressionToQuadruples(lexed.tokens);
cout << formatQuadruples(parsed.quads) << endl;
```

- 先调用 `lexInput` 将源文本转为 Token 序列
- 再调用 `analyseExpressionToQuadruples` 完成语法检查与四元式生成
- 词法/语法出错时输出错误信息，不生成四元式

### 2. 词法分析（`lexer.cpp`）

词法分析器逐字符扫描输入，识别 PL/0 表达式所需的单词种类：

- `ident`：以字母开头的标识符（统一转小写）
- `number`：无符号整数
- `plus` / `minus` / `times` / `slash`：四则运算符
- `lparen` / `rparen`：括号
- `$`：输入结束标记

每个 Token 记录 `type`、`lexeme` 及 `line`、`column`，便于语法报错时定位。非法字符会立即返回词法错误。

### 3. 四元式生成核心（`parser.cpp`）

#### （1）数据结构

```cpp
struct Quadruple {
    std::string op;      // 运算符
    std::string arg1;    // 第一操作数
    std::string arg2;    // 第二操作数
    std::string result;  // 结果临时变量
};
```

`ExpressionParser` 内部维护：

- `quads`：已生成的四元式列表
- `tempCounter` : 临时变量计数器
- `index`：当前待匹配的 Token 下标

#### （2）emit：语义动作的核心

```cpp
string emit(const string& op, const string& arg1, const string& arg2) {
    string target = newTemp();
    Quadruple q;
    q.op = op;
    q.arg1 = arg1;
    q.arg2 = arg2;
    q.result = target;
    quads.push_back(q);
    return target;   // 返回结果 place，供上层继续引用
}
```

每次产生一条四元式，并**返回结果临时变量名**作为该子表达式的语义值（`place`）。上层语法函数通过返回值传递语义信息，实现语法制导翻译。

#### （3）factor()：因子翻译

```cpp
string factor() {
    if (current().type == "ident" || current().type == "number") {
        string value = current().lexeme;
        ++index;
        return value;                    // 直接返回操作数名字
    }
    if (match("lparen")) {
        string inner = expression();     // 递归分析括号内表达式
        expect("rparen", "缺少右括号 ')'。");
        return inner;                    // 括号不改变语义值
    }
    throw runtime_error(...);
}
```

#### （4）term()：项翻译（处理 \* /）

```cpp
string term() {
    string left = factor();
    while (current().type == "times" || current().type == "slash") {
        string op = current().lexeme;
        ++index;
        string right = factor();
        left = emit(op, left, right);    // 生成四元式，left 更新为结果 place
    }
    return left;
}
```

`*`、`/` 在 `term()` 中先于 `expression()` 里的 `+`、`-` 被处理，从而保证运算符优先级正确。

#### （5）expression()：表达式翻译（处理 + - 及一元号）

```cpp
string expression() {
    bool leadingMinus = false;
    if (match("plus")) {
        // 一元正号，语义值不变
    } else if (match("minus")) {
        leadingMinus = true;
    }

    string left = term();
    if (leadingMinus) {
        left = emit("-", "0", left);     // 一元负号 → 0 - x
    }

    while (current().type == "plus" || current().type == "minus") {
        string op = current().lexeme;
        ++index;
        string right = term();
        left = emit(op, left, right);
    }
    return left;
}
```

#### （6）单操作数表达式的处理

若输入仅为一个标识符或常数（如 `a` 或 `42`），分析过程中不会产生二元运算四元式。为保证“语法正确的表达式均有中间代码输出”，在 `parse()` 末尾补充一条赋值四元式：

```cpp
if (quads.empty()) {
    Quadruple q;
    q.op = "=";
    q.arg1 = place;
    q.arg2 = "-";
    q.result = newTemp();
    quads.push_back(q);
}
```

### 4. 输出格式化（`formatQuadruples`）

将四元式向量逐条格式化为实验要求的文本形式，每行一条：

```text
(op, arg1, arg2, result)
```

## 目录结构

```text
lab5/
  analyse/
    main.cpp
    lexer.h
    lexer.cpp
    parser.h
    parser.cpp
    input.txt
  case/
    case01.txt ... case20.txt
  result/
    case01_result.txt ... case20_result.txt   # 由脚本生成
  run_cases.ps1
  README.md
```

## 运行方式

运行全部测试：

```powershell
powershell -ExecutionPolicy Bypass -File .\run_cases.ps1
```

运行单个测试（示例：case03）：

```powershell
powershell -ExecutionPolicy Bypass -File .\run_cases.ps1 -Case 3
```

若 `g++` 不在 PATH，可显式指定：

```powershell
powershell -ExecutionPolicy Bypass -File .\run_cases.ps1 -Compiler "D:\path\to\g++.exe"
```

## 测试用例（20 组）

`case/` 中已提供 20 组测试用例，涵盖了基础核心语法、边界语义特例以及健壮性错误拦截：

| 用例   | 输入                     | 说明                                                 |
| ------ | ------------------------ | ---------------------------------------------------- |
| case01 | `a * (b + c)`            | 与实验指导书样例一致                                 |
| case02 | `(a + b) * (c - d)`      | 两个括号子表达式相乘                                 |
| case03 | `a + b * c - d`          | 混合四则运算与优先级                                 |
| case04 | `(a + b) / (c + d)`      | 除法与括号                                           |
| case05 | `-a + b`                 | 表达式级一元负号                                     |
| case06 | `a * (-b + c)`           | 括号内一元负号                                       |
| case07 | `((a + b) * c) / d`      | 多层括号嵌套                                         |
| case08 | `x1 + x2 * x3 - x4 / x5` | 多变量混合运算                                       |
| case09 | `(a + b + c) * d`        | 连续加法后乘法                                       |
| case10 | `a - (b - c * (d + e))`  | 复杂嵌套表达式                                       |
| case11 | `a`                      | 单操作数边界，验证赋值兜底逻辑                       |
| case12 | `2026`                   | 单纯数字边界，验证无运算符时生成赋值四元式           |
| case13 | `+a + b`                 | 一元正号测试，验证不产生额外四元式                   |
| case14 | `a - b - c`              | 同级算符连续运算，验证左结合性生成顺序               |
| case15 | `AbC * (b + C)`          | 大大小小写混合输入，验证词法转换为全小写             |
| case16 | `   a   \n  + \nb * c`   | 极端排版与多行混排，验证空白符过滤机制               |
| case17 | `a @ b`                  | 词法错误（非法字符），测试错误精准拦截               |
| case18 | `(a + b * c`             | 语法错误（缺少右括号），测试括号匹配异常抛出         |
| case19 | `a + b c`                | 语法错误（多余尾随符号），测试表达式合法结束后的过滤 |
| case20 | `a + * b`                | 语法错误（连续二元算符），测试因操作数缺失引起的异常 |

运行脚本后会在 `result/` 生成对应结果文件。

例如，正向测试 `case01` 的输出结果为：

```text
(+, b, c, t1)
(*, a, t1, t2)
```

逆向测试 `case17`（词法错误）的拦截结果为：

```text
词法错误：第 1 行第 3 列，非法字符 '@'。
```
