# 实验二词法分析

## 目录结构

```text
实验二/
  analyse/              队友编写的词法分析程序
  case/                 输入源程序测试用例
    case01.txt
    ...
    case11.txt
  result/               每组用例运行后生成的输出结果
    case01_result.txt
    ...
    case11_result.txt
  run_cases.ps1         测试运行脚本
  测试用例说明.md       每组测试用例的详细说明
```

## 文件说明

- `case/caseXX.txt`：第 XX 组输入源程序。
- `result/caseXX_result.txt`：第 XX 组用例运行后生成的输出结果。
- `run_cases.ps1`：批量运行或单独运行测试用例，并刷新 `result/` 中输出结果的脚本。
- `测试用例说明.md`：每组测试用例说明。

## 运行方式

运行全部测试：

```powershell
powershell -ExecutionPolicy Bypass -File .\run_cases.ps1
```

运行单个测试，例如 `case04`：

```powershell
powershell -ExecutionPolicy Bypass -File .\run_cases.ps1 -Case 4
```

脚本会在临时目录中编译并运行 `analyse/analyse.cpp`，把对应 case 临时写成程序需要的 `input.txt`，再将生成的 `output.txt` 保存到 `result/`。
