# SPDX-License-Identifier: GPL-3.0-only
# FM1VST on Windows: configure a build tree with Ninja and clang-cl for the C (the cores) and the C++ (JUCE, the
# engine), on the MSVC ABI and the Windows SDK of Visual Studio 2022 (the Build Tools are enough).
#
#   powershell -ExecutionPolicy Bypass -File tools\win\configure.ps1 [-Build build-win] [cmake arguments..]
#   powershell -ExecutionPolicy Bypass -File tools\win\build.ps1 [-Build build-win] [targets..]
#
# e.g. configure.ps1 -DFM1_ONLY_CORES="elasticat;felucca" -DEC_SOURCE=D:/src/elasticatfm1
#
# Needs: Visual Studio 2022 or its Build Tools ("Desktop development with C++"); LLVM/clang 17 or newer (winget install
# LLVM.LLVM, or a release's clang+llvm-*-x86_64-pc-windows-msvc archive unpacked anywhere: $env:FM1_LLVM); Python 3
# with Pillow and fontTools (py -m venv build-win-venv; build-win-venv\Scripts\pip install Pillow fonttools numpy:
# found there, or $env:CR_PYTHON); Git (CMake fetches JUCE).
param([string]$Build = 'build-win', [Parameter(ValueFromRemainingArguments = $true)][string[]]$CMakeArgs)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
. (Join-Path $PSScriptRoot 'env.ps1')

$py = $env:CR_PYTHON
if (-not $py) {
    $venv = Join-Path $root 'build-win-venv\Scripts\python.exe'
    if (Test-Path $venv) { $py = $venv }
}
$args2 = @('-S', $root, '-B', (Join-Path $root $Build), '-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release',
           '-DCMAKE_C_COMPILER=clang-cl', '-DCMAKE_CXX_COMPILER=clang-cl', '-DCMAKE_RC_COMPILER=llvm-rc',
           '-DCMAKE_LINKER=lld-link')
if ($py) { $args2 += "-DCR_PYTHON=$py" }
if ($CMakeArgs) { $args2 += $CMakeArgs }
& cmake @args2
exit $LASTEXITCODE
