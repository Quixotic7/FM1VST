# SPDX-License-Identifier: GPL-3.0-only
# Build a tree configured by tools\win\configure.ps1:  build.ps1 [-Build build-win] [targets..]
# The VST3 is installed to %LOCALAPPDATA%\Programs\Common\VST3\FM1VST.vst3 after each build (unless configured with
# -DFM1_COPY_PLUGIN=OFF); the Standalone is <build>\FM1VST_artefacts\Release\Standalone\FM1VST.exe, its cores beside it.
param([string]$Build = 'build-win', [Parameter(ValueFromRemainingArguments = $true)][string[]]$Targets)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
. (Join-Path $PSScriptRoot 'env.ps1')
$a = @('--build', (Join-Path $root $Build))
foreach ($t in $Targets) { $a += @('--target', $t) }
& cmake @a
exit $LASTEXITCODE
