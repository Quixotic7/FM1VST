# SPDX-License-Identifier: GPL-3.0-only
# The Windows build's environment, dot-sourced by tools\win\configure.ps1 and build.ps1: Visual Studio 2022's x64 tools
# (vcvars64, its variables imported into this PowerShell), then LLVM's bin first on PATH ($env:FM1_LLVM, else
# %ProgramFiles%\LLVM, else %LOCALAPPDATA%\Programs\LLVM*).
if ($env:FM1_WIN_ENV -eq '1') { return }

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = $null
if (Test-Path $vswhere) {
    $vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
}
if (-not $vs) { throw 'FM1VST: Visual Studio 2022 or its Build Tools with the C++ x64 tools not found' }
$vcvars = Join-Path $vs 'VC\Auxiliary\Build\vcvars64.bat'
cmd /c "`"$vcvars`" >nul && set" | ForEach-Object {
    if ($_ -match '^([^=]+)=(.*)$') { Set-Item -Path "env:$($Matches[1])" -Value $Matches[2] }
}

if (-not $env:FM1_LLVM) {
    if (Test-Path (Join-Path $env:ProgramFiles 'LLVM\bin\clang.exe')) { $env:FM1_LLVM = Join-Path $env:ProgramFiles 'LLVM' }
    else {
        $d = Get-ChildItem (Join-Path $env:LOCALAPPDATA 'Programs') -Directory -Filter 'LLVM*' -ErrorAction SilentlyContinue |
             Where-Object { Test-Path (Join-Path $_.FullName 'bin\clang.exe') } | Sort-Object Name -Descending | Select-Object -First 1
        if ($d) { $env:FM1_LLVM = $d.FullName }
    }
}
if (-not $env:FM1_LLVM) { throw 'FM1VST: LLVM/clang not found: winget install LLVM.LLVM, or set $env:FM1_LLVM to an LLVM folder' }
$env:PATH = (Join-Path $env:FM1_LLVM 'bin') + ';' + $env:PATH

# Pillow's raqm (the font generators of ChoralRoot, Felucca and their forks) loads fribidi at run time, which Pillow
# does not ship on Windows: a folder holding fribidi-0.dll (or MSYS2's libfribidi-0.dll), $env:FM1_FRIBIDI, else
# %LOCALAPPDATA%\Programs\fribidi\bin, goes on PATH for the configure check and the generate steps
if (-not $env:FM1_FRIBIDI) {
    $fb = Join-Path $env:LOCALAPPDATA 'Programs\fribidi\bin'
    if (Test-Path $fb) { $env:FM1_FRIBIDI = $fb }
}
if ($env:FM1_FRIBIDI) { $env:PATH = $env:FM1_FRIBIDI + ';' + $env:PATH }
# Rust (the fm1emu core, the emulated firmwares: core-glue/fm1emu): rustup's cargo, if installed without PATH
$cb = Join-Path $env:USERPROFILE '.cargo' | Join-Path -ChildPath 'bin'
if ((Test-Path (Join-Path $cb 'cargo.exe')) -and -not ($env:PATH -split ';' -contains $cb)) { $env:PATH = $cb + ';' + $env:PATH }
$env:FM1_WIN_ENV = '1'
