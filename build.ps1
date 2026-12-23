param([switch]$Run, [switch]$Test)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
if (-not (Get-Command cl.exe -ErrorAction SilentlyContinue)) {
    $locator = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (-not (Test-Path -LiteralPath $locator)) { throw 'Install Visual Studio Build Tools with Desktop development with C++.' }
    $installation = & $locator -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if (-not $installation) { throw 'The Visual Studio C++ compiler component was not found.' }
    $developerCommand = Join-Path $installation 'Common7\Tools\VsDevCmd.bat'
    $environmentLines = & $env:ComSpec /d /c "call `"$developerCommand`" -no_logo -arch=x64 >nul && set"
    if ($LASTEXITCODE -ne 0) { throw 'Could not load the Visual Studio developer environment.' }
    foreach ($entry in $environmentLines) {
        if ($entry -match '^([^=]+)=(.*)$') { Set-Item -LiteralPath "Env:$($Matches[1])" -Value $Matches[2] }
    }
}
$outputDirectory = Join-Path $PSScriptRoot 'build'
New-Item -ItemType Directory -Path $outputDirectory -Force | Out-Null
Push-Location $outputDirectory
try {
    $common = @('/nologo', '/std:c++17', '/EHsc', '/W4', '/WX', '/O2', '/MT', '/utf-8', '/DUNICODE', '/D_UNICODE')
    & cl.exe @common (Join-Path $PSScriptRoot 'src\main.cpp') '/Fe:Tetris.exe' '/link' '/SUBSYSTEM:WINDOWS' 'user32.lib' 'gdi32.lib' 'shell32.lib' 'ole32.lib'
    if ($LASTEXITCODE -ne 0) { throw 'Tetris compilation failed.' }
    if ($Test) {
        & cl.exe @common (Join-Path $PSScriptRoot 'src\tests.cpp') '/Fe:TetrisTests.exe'
        if ($LASTEXITCODE -ne 0) { throw 'Test compilation failed.' }
        & .\TetrisTests.exe
        if ($LASTEXITCODE -ne 0) { throw 'The C++ rule tests failed.' }
    }
    Write-Host "Built: $outputDirectory\Tetris.exe"
    if ($Run) { Start-Process -FilePath (Join-Path $outputDirectory 'Tetris.exe') }
} finally { Pop-Location }
