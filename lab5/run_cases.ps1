param(
    [int]$Case = 0,
    [string]$Compiler = "g++"
)

$ErrorActionPreference = "Stop"
$Utf8NoBom = New-Object System.Text.UTF8Encoding($false)
$OutputEncoding = $Utf8NoBom
[Console]::OutputEncoding = $Utf8NoBom

$Root = Split-Path -Parent $MyInvocation.MyCommand.Path
$AnalyseDir = Join-Path $Root "analyse"
$CaseDir = Join-Path $Root "case"
$ResultDir = Join-Path $Root "result"
$Sources = @(
    (Join-Path $AnalyseDir "main.cpp"),
    (Join-Path $AnalyseDir "lexer.cpp"),
    (Join-Path $AnalyseDir "parser.cpp")
)
$TempDir = Join-Path $env:TEMP ("pl0_quad_runner_" + [guid]::NewGuid().ToString("N"))

if (!(Get-Command $Compiler -ErrorAction SilentlyContinue) -and !(Test-Path -LiteralPath $Compiler)) {
    throw "Compiler '$Compiler' was not found. Please install MinGW-w64/GCC and add g++ to PATH, or run with -Compiler pointing to g++.exe."
}

$CompilerCommand = $Compiler
if (Test-Path -LiteralPath $Compiler) {
    $CompilerCommand = (Resolve-Path -LiteralPath $Compiler).Path
    $CompilerDir = Split-Path -Parent $CompilerCommand
    if ($env:Path -notlike "*$CompilerDir*") {
        $env:Path = "$CompilerDir;$env:Path"
    }
}

try {
    New-Item -ItemType Directory -Path $TempDir | Out-Null
    New-Item -ItemType Directory -Path $ResultDir -Force | Out-Null

    $Exe = Join-Path $TempDir "quad.exe"
    & $CompilerCommand -std=c++11 -finput-charset=UTF-8 -fexec-charset=UTF-8 @Sources -o $Exe

    if ($LASTEXITCODE -ne 0) {
        throw "compile failed"
    }

    if ($Case -gt 0) {
        $caseFiles = @((Join-Path $CaseDir ("case{0:D2}.txt" -f $Case)))
    }
    elseif (Test-Path -LiteralPath $CaseDir) {
        $caseFiles = @(Get-ChildItem -LiteralPath $CaseDir -Filter "case*.txt" | Sort-Object Name | Select-Object -ExpandProperty FullName)
    }
    else {
        $caseFiles = @()
    }

    if ($caseFiles.Count -eq 0) {
        throw "No test cases found. Please add case files such as case\case01.txt."
    }

    $results = @()

    foreach ($casePath in $caseFiles) {
        $name = [System.IO.Path]::GetFileNameWithoutExtension($casePath)
        $resultPath = Join-Path $ResultDir "$name`_result.txt"

        if (!(Test-Path -LiteralPath $casePath)) {
            throw "missing $casePath"
        }

        $sourceText = Get-Content -Raw -Encoding UTF8 $casePath
        [System.IO.File]::WriteAllText((Join-Path $TempDir "input.txt"), $sourceText, $Utf8NoBom)

        Push-Location $TempDir
        try {
            $outputText = (& $Exe | Out-String).TrimEnd()
        }
        finally {
            Pop-Location
        }

        Write-Host $name
        Write-Host $outputText
        Write-Host ""

        [System.IO.File]::WriteAllText($resultPath, $outputText, $Utf8NoBom)

        $results += [pscustomobject]@{
            Case = $name
            Result = $resultPath
        }
    }

    $results | Format-Table -AutoSize
}
finally {
    if (Test-Path -LiteralPath $TempDir) {
        Remove-Item -LiteralPath $TempDir -Recurse -Force
    }
}
