param(
    [int]$Case = 0
)

$ErrorActionPreference = "Stop"

$Root = Split-Path -Parent $MyInvocation.MyCommand.Path
$AnalyseDir = Join-Path $Root "analyse"
$CaseDir = Join-Path $Root "case"
$ResultDir = Join-Path $Root "result"
$Source = Join-Path $AnalyseDir "analyse.cpp"
$TempDir = Join-Path $env:TEMP ("pl0_case_runner_" + [guid]::NewGuid().ToString("N"))

try {
    New-Item -ItemType Directory -Path $TempDir | Out-Null
    New-Item -ItemType Directory -Path $ResultDir -Force | Out-Null

    $Exe = Join-Path $TempDir "analyse.exe"
    & g++ -std=c++11 $Source -o $Exe

    if ($LASTEXITCODE -ne 0) {
        throw "compile failed"
    }

    $caseNumbers = if ($Case -gt 0) { @($Case) } else { 1..11 }
    $results = @()
    $utf8NoBom = New-Object System.Text.UTF8Encoding($false)

    foreach ($i in $caseNumbers) {
        $name = "case{0:D2}" -f $i
        $casePath = Join-Path $CaseDir "$name.txt"
        $resultPath = Join-Path $ResultDir "$name`_result.txt"

        if (!(Test-Path -LiteralPath $casePath)) {
            throw "missing $casePath"
        }

        $sourceText = Get-Content -Raw -Encoding UTF8 $casePath
        [System.IO.File]::WriteAllText((Join-Path $TempDir "input.txt"), $sourceText, $utf8NoBom)

        Push-Location $TempDir
        try {
            & $Exe | Out-Null
        }
        finally {
            Pop-Location
        }

        $outputText = Get-Content -Raw -Encoding UTF8 (Join-Path $TempDir "output.txt")
        [System.IO.File]::WriteAllText($resultPath, $outputText, $utf8NoBom)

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
