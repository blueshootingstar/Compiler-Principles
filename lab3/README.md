# 实验三 SLR(1) 语法分析

## 目录结构

```text
lab3/
  analyse/              SLR(1) 语法分析程序
    main.cpp
    lexer.h
    lexer.cpp
    parser.h
    parser.cpp
    input.txt
  case/                 输入测试用例，运行前由测试编写者创建
    case01.txt
    case02.txt
    ...
  result/               脚本运行后自动生成输出结果
  run_cases.ps1         批量运行脚本
```

## 功能说明

程序使用 SLR(1) 表驱动分析方法，支持两类输入：

- 实验二输出的二元组序列，例如 `(ident, a)`。
- 直接 PL/0 源语言，例如 `(a+15)*b`、`if a<=b then write(a)`。

分析对象覆盖算术表达式、条件表达式、语句和完整 PL/0 程序。选做内容中，表达式因子额外支持 C 风格数组元素和函数调用，例如 `arr[i+1]`、`f(x, 3)`。

## 测试用例编写参考

- 正确表达式：如一元正负号、四则运算优先级、括号嵌套、数组元素 `a[i+1]`、函数调用 `f(x, 3)`。
- 正确条件：如 `odd x`、`a <= b + 1`、`x # y`。
- 正确语句：如赋值语句、`if ... then ...`、`while ... do ...`、`call`、`read(...)`、`write(...)`、`begin ... end`。
- 正确完整程序：可包含 `const`、`var`、`procedure`、复合语句和末尾句号 `.`。
- 二元组输入：可直接使用实验二输出形式，例如 `(ident, a)`、`(plus, +)`。
- 大小写不敏感：直接源语言中的 `CONST`、`Begin`、`A1` 会按小写形式处理。

测试文件放在 `case/` 目录下，文件名建议使用 `case01.txt`、`case02.txt` 等形式。用例数量不固定，脚本会自动扫描所有 `case*.txt`。

程序可能出现的输出情况如下：

- `语法正确`：输入符号串符合当前 SLR(1) 文法。
- `语法错误：...`：词法和输入格式都合法，但符号串不符合语法规则，例如缺右括号、缺操作数、条件表达式缺关系运算符。
- `词法错误：...`：直接源语言中出现非法字符、单独的 `:`，或二元组输入中包含实验二输出的 `(error, x)`。
- `输入格式错误：...`：输入为空，或二元组文本本身格式不对，例如缺少逗号、缺少右括号、单词种类名称未知。
- `文法错误：...`：当前文法或 SLR(1) 分析表构造存在问题，这不属于测试输入的语法错误。

## 运行方式

运行全部测试：

```powershell
powershell -ExecutionPolicy Bypass -File .\run_cases.ps1
```

运行单个测试，例如 `case04`：

```powershell
powershell -ExecutionPolicy Bypass -File .\run_cases.ps1 -Case 4
```

脚本会临时编译 `analyse/` 下的 C++ 源文件，扫描 `case/` 下所有 `case*.txt`，再捕获屏幕输出并保存到 `result/`。如果只运行单个用例，`-Case 4` 会查找 `case/case04.txt`。

## 编译环境

脚本默认使用 PATH 中的 `g++`：

```powershell
powershell -ExecutionPolicy Bypass -File .\run_cases.ps1
```

如果 `g++` 不在 PATH 中，可以显式指定编译器路径：

```powershell
powershell -ExecutionPolicy Bypass -File .\run_cases.ps1 -Compiler "D:\path\to\g++.exe"
```

如果提示找不到编译器，需要安装 MinGW-w64/GCC，并把 `g++.exe` 所在的 `bin` 目录加入 PATH，或使用 `-Compiler` 参数指定完整路径。

边界与鲁棒性测试：
case1:测试是否正确处理大小写转换
case2：能否正确识别长数字token

词法分析测试：
case3：冒号错误使用
case4：识别非法字符
case5：测试二元组输入

语法成功路径测试：
case6：完整程序测试
case7：子结构测试，验算数表达式的优先级和括号嵌套
case8：子结构测试：验证odd关键字构成的条件表达式
case9：子结构测试：验证条件语句和不等号#
case10：过程测试：验证procedure定义与call语句

错误诊断测试
case11：括号匹配错误
case12：关键词遗漏：if后面缺少then
case13：分号遗漏：常量定义结束后缺少分号
case14：操作数缺失：运算符之后紧跟另一个运算符
case15：关键词遗漏：while之后没有do
case16：复合语句不完整：缺少end
case17：错误二元组：输入二元组中包含错误token