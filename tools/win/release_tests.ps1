# SPDX-License-Identifier: GPL-3.0-only
#Requires -Version 7
# The test suite on a public Windows Release build (.github/workflows/release.yml's windows-x64 job, or by hand):
#
#   pwsh -File tools\win\release_tests.ps1 [-Build build-release]
#
# tools/release_tests.sh for Windows, with the same rule: ctest, every test must pass, and the only skips allowed are
# those a public build already makes (param_test for the cores without a parameter map, tier2_test: the release
# configures no Tier 2 slots). Any other skip (plugin_test, knob_test, a core's smoke or conformance test ..) fails.
# (The tests Windows does not register at all, the golden checks, replay_test and the macOS-only ones, are not skips.)
param([string]$Build = 'build-release')
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
. (Join-Path $PSScriptRoot 'env.ps1')
$dir = if ([System.IO.Path]::IsPathRooted($Build)) { $Build } else { Join-Path $root $Build }
$allowed = '^(param_test_[a-z0-9]+|tier2_test)$'
$jobs = if ($env:NUMBER_OF_PROCESSORS) { $env:NUMBER_OF_PROCESSORS } else { 4 }

$log = New-TemporaryFile
& ctest --test-dir $dir -C Release --output-on-failure -j $jobs 2>&1 | Tee-Object -FilePath $log.FullName
$st = $LASTEXITCODE
if ($st -ne 0) {
    Write-Host "release_tests: ctest failed (exit $st)"
    exit $st
}
$lines = Get-Content $log.FullName
$skipped = @($lines | ForEach-Object { if ($_ -match '^\s*\d+ - (\S+) \(Skipped\)\s*$') { $Matches[1] } })
$bad = @($skipped | Where-Object { $_ -notmatch $allowed })
if ($bad.Count -gt 0) {
    Write-Host "::error title=release_tests::skipped, but a public build must run them: $($bad -join ' ')"
    Write-Host "release_tests: skipped, but a public build must run them: $($bad -join ' ')"
    exit 1
}
$summary = @($lines | Where-Object { $_ -match 'tests passed|tests failed' }) | Select-Object -Last 1
Write-Host "release_tests: ok: $summary; skipped as a public build does: $($skipped -join ' ')"
exit 0
