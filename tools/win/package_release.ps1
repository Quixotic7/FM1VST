# SPDX-License-Identifier: GPL-3.0-only
#Requires -Version 7
# Checks a public Windows Release build and packages it: the same on CI (.github/workflows/release.yml's windows-x64
# job) and on a Windows machine. tools/package_release.sh's Windows twin (pwsh 7: the zip's entries need '/').
#
#   pwsh -File tools\win\package_release.ps1 [-Build build-release] [-Out <dir>]      (Out default: <Build>\dist)
#
# Build is a tree configured by tools\win\configure.ps1 with -DFM1_PUBLIC_BUILD=ON -DFM1_COPY_PLUGIN=OFF and built.
# Reads <Build>\release-manifest.tsv (CMakeLists.txt). The checks, each fatal:
#   - the manifest: a public build, the version (FM1_RELEASE_VERSION, the tag, when set); its cores are exactly
#     tools/release/cores.tsv's, none of them gated
#   - the VST3 (FM1VST.vst3\Contents\x86_64-win\FM1VST.vst3, its cores in Contents\Resources\cores) and the Standalone
#     (FM1VST.exe, cores\ beside it): exactly those cores and no gated one; the DLL's and the exe's version resource;
#     every PE in them x64, importing nothing but Windows' own DLLs and the Visual C++ runtime (no MSYS2 / MinGW,
#     fribidi, Python or LLVM DLL that happened to be on the build machine's PATH)
#   - each core's licences (licences/cores/<id>/), as package_release.sh: its LICENSE, every LICENSES/<file> its
#     LICENSING.md names (texts a firmware's tree lacks from core-glue/<family>/licences/<id>/)
#   - no raw preset source (no .syx, nothing from assets/cz1-factory or assets/prophet5-factory, no file whose content
#     is one of the cores' .syx files)
#   - the zip: both formats, the public cores in each, no gated core's name anywhere in it
# Writes to Out: FM1VST-<version>-Windows-x64.zip (FM1VST.vst3\, Standalone\ (FM1VST.exe, cores\, licenses\),
# INSTALL-Windows.txt, README.txt, LICENSE, licences\), SHA256SUMS-Windows (the zip's) and RELEASE-NOTES-Windows.md
# (the Windows part of the release's body; release.yml's publish job merges it with the macOS notes).
# Unsigned (no Authenticode certificate yet): SmartScreen warns about FM1VST.exe on first run (INSTALL-Windows.txt).
param([string]$Build = 'build-release', [string]$Out = '')
$ErrorActionPreference = 'Stop'
$here = $PSScriptRoot
$root = (Resolve-Path (Join-Path $here '..\..')).Path
$rel = Join-Path $root 'tools\release'
. (Join-Path $here 'env.ps1')    # (dumpbin, from Visual Studio's x64 tools)
$build = (Resolve-Path $(if ([IO.Path]::IsPathRooted($Build)) { $Build } else { Join-Path $root $Build })).Path
if (-not $Out) { $Out = Join-Path $build 'dist' }
$manifest = Join-Path $build 'release-manifest.tsv'
$script:fails = 0

function Die([string]$m) { Write-Host "::error title=package_release::$m"; Write-Host "package_release: FAIL: $m"; exit 1 }
function Bad([string]$m) { Write-Host "package_release: FAIL: $m"; $script:fails++ }
function Ok([string]$m) { Write-Host "package_release: ok: $m" }
function Check-Fails { if ($script:fails -ne 0) { Die "$($script:fails) check(s) failed" } }
function Write-Text([string]$path, [string]$text, [switch]$Crlf) {
    $t = $text -replace "`r`n", "`n"
    if ($Crlf) { $t = $t -replace "`n", "`r`n" }
    [IO.File]::WriteAllText($path, $t, [Text.UTF8Encoding]::new($false))
}
function Sorted([object[]]$a) { if (-not $a) { return @() }; return @([string[]]$a | Sort-Object -CaseSensitive -Unique) }
function Join-Ids([object[]]$a) { return ($a -join ' ') }
function Norm([string]$p) { return ($p -replace '\\', '/').TrimEnd('/') }

# ---- the manifest
if (-not (Test-Path $manifest)) { Die "$manifest missing (configure with this tree's CMakeLists.txt)" }
$rows = @(Get-Content -LiteralPath $manifest -Encoding utf8 | Where-Object { $_ } | ForEach-Object { , ($_ -split "`t") })
function Info([string]$k) { foreach ($r in $rows) { if ($r[0] -eq 'info' -and $r[1] -eq $k) { return $(if ($r.Count -gt 2) { $r[2] } else { '' }) } }; return '' }
$version = Info 'version'
if (-not $version) { Die 'no version in the manifest' }
if ((Info 'public_build') -ne 'ON') { Die 'not a public build (configure with -DFM1_PUBLIC_BUILD=ON)' }
if ($env:FM1_RELEASE_VERSION -and $env:FM1_RELEASE_VERSION -ne $version) {
    Die "the tag says $($env:FM1_RELEASE_VERSION), CMakeLists.txt's project() says $version"
}
$tsv = @(Get-Content -LiteralPath (Join-Path $rel 'cores.tsv') -Encoding utf8 | Where-Object { $_ -and -not $_.StartsWith('#') } |
         ForEach-Object { , ($_ -split "`t") })
$order = @($tsv | ForEach-Object { $_[0] })
$names = @{}; foreach ($t in $tsv) { $names[$t[0]] = $t[1] }
$expected = Sorted $order
$coreRows = @($rows | Where-Object { $_[0] -eq 'core' })
$built = Sorted @($coreRows | ForEach-Object { $_[1] })
$gated = Sorted @($rows | Where-Object { $_[0] -eq 'gated' } | ForEach-Object { $_[1] })
if ((Join-Ids $built) -cne (Join-Ids $expected)) {
    Die "the build's cores ($(Join-Ids $built)) are not the public set ($(Join-Ids $expected))"
}
foreach ($g in $gated) { if ($expected -ccontains $g) { Die "$g is both gated and in tools/release/cores.tsv" } }
$ncores = $expected.Count
Ok "manifest: FM1VST $version, public, Windows x64, $ncores cores ($(Join-Ids $built)); gated left out: $(Join-Ids $gated)"

$art = Join-Path $build 'FM1VST_artefacts\Release'
$vst3 = Join-Path $art 'VST3\FM1VST.vst3'
$vst3Dll = Join-Path $vst3 'Contents\x86_64-win\FM1VST.vst3'
$saDir = Join-Path $art 'Standalone'
$exe = Join-Path $saDir 'FM1VST.exe'

# ---- the PE files: x64, and what they import
function Get-Machine([string]$f) {
    $fs = [IO.File]::OpenRead($f)
    try {
        $br = [IO.BinaryReader]::new($fs)
        if ($fs.Length -lt 64 -or $br.ReadUInt16() -ne 0x5A4D) { return $null }    # (MZ)
        $fs.Position = 0x3C; $pe = $br.ReadInt32()
        if ($pe -lt 0 -or $pe + 6 -gt $fs.Length) { return $null }
        $fs.Position = $pe
        if ($br.ReadUInt32() -ne 0x00004550) { return $null }                       # (PE\0\0)
        return $br.ReadUInt16()
    } finally { $fs.Dispose() }
}
$dumpbin = Get-Command dumpbin -ErrorAction SilentlyContinue
$readobj = Get-Command llvm-readobj -ErrorAction SilentlyContinue
if (-not $dumpbin -and -not $readobj) { Die 'neither dumpbin (Visual Studio) nor llvm-readobj (LLVM) found: the imports cannot be checked' }
function Get-Imports([string]$f) {
    if ($dumpbin) {
        $o = & $dumpbin.Source /nologo /dependents $f
        $on = $false; $r = @()
        foreach ($l in $o) {
            if ($l -match 'has the following dependencies') { $on = $true; continue }
            if ($on -and $l -match '^\s+(\S+\.(dll|DLL|drv|sys|exe))\s*$') { $r += $Matches[1] }
            elseif ($on -and $l -match '^\s*Summary') { break }
        }
        return $r
    }
    return @(& $readobj.Source --coff-imports $f | ForEach-Object { if ($_ -match '^\s*Name:\s+(\S+\.dll)\s*$') { $Matches[1] } })
}
# (the Visual C++ runtime: FM1VST links it dynamically, /MD; INSTALL-Windows.txt names the redistributable)
$vcrt = '^(vcruntime140(_1)?|msvcp140(_1|_2|_atomic_wait|_codecvt_ids)?|concrt140|vcomp140)\.dll$'
$sys32 = Join-Path $env:SystemRoot 'System32'
$script:vcUsed = @{}
function Check-PEs([string]$label, [string]$dir) {
    $n = 0
    foreach ($f in Get-ChildItem -LiteralPath $dir -Recurse -File) {
        $m = Get-Machine $f.FullName
        if ($null -eq $m) { continue }
        $n++
        $relf = $f.FullName.Substring($dir.Length).TrimStart('\')
        if ($m -ne 0x8664) { Bad ("${label}: $relf is machine 0x{0:X4}, not x64 (0x8664)" -f $m) }
        foreach ($d in Get-Imports $f.FullName) {
            if ($d -match $vcrt) { $script:vcUsed[$d.ToLowerInvariant()] = 1; continue }
            if ($d -match '^(api|ext)-ms-win-') { continue }
            if (Test-Path -LiteralPath (Join-Path $sys32 $d)) { continue }
            Bad "${label}: $relf imports $d, which is neither Windows' nor the Visual C++ runtime's"
        }
    }
    return $n
}
function Check-Cores([string]$label, [string]$dir) {
    if (-not (Test-Path -LiteralPath $dir)) { Bad "${label}: $dir missing"; return }
    $items = @(Get-ChildItem -LiteralPath $dir -Force)
    $cores = Sorted @($items | Where-Object { $_.Name.EndsWith('.fm1core') } | ForEach-Object { $_.Name.Substring(0, $_.Name.Length - 8) })
    if ((Join-Ids $cores) -cne (Join-Ids $expected)) { Bad "${label}: its cores folder holds ($(Join-Ids $cores)), not the public set" }
    $other = @($items | Where-Object { -not $_.Name.EndsWith('.fm1core') } | ForEach-Object { $_.Name })
    if ($other.Count) { Bad "${label}: other files in its cores folder: $(Join-Ids $other)" }
    foreach ($g in $gated) { if (Test-Path -LiteralPath (Join-Path $dir "$g.fm1core")) { Bad "${label}: the gated core $g is in it" } }
}
function Check-Version([string]$label, [string]$f) {
    $v = (Get-Item -LiteralPath $f).VersionInfo
    $pv = "$($v.ProductVersion)".Trim()
    if ($pv -ne $version -and -not $pv.StartsWith("$version.")) { Bad "${label}: version resource '$pv', not $version" }
    return $pv
}

# ---- the staging folder: the bundles copied without the linker's by-products (.lib, .exp, .pdb, .ilk)
$name = "FM1VST-$version-Windows-x64"
New-Item -ItemType Directory -Force -Path $Out | Out-Null
$Out = (Resolve-Path $Out).Path
$stage = Join-Path $Out $name
foreach ($p in @($stage, (Join-Path $Out "$name.zip"), (Join-Path $Out 'SHA256SUMS-Windows'), (Join-Path $Out 'RELEASE-NOTES-Windows.md'))) {
    if (Test-Path -LiteralPath $p) { Remove-Item -LiteralPath $p -Recurse -Force }
}
$byproducts = '\.(lib|exp|pdb|ilk)$'
$script:dropped = @()
function Copy-Tree([string]$src, [string]$dst) {
    New-Item -ItemType Directory -Force -Path $dst | Out-Null
    foreach ($i in Get-ChildItem -LiteralPath $src -Force) {
        $t = Join-Path $dst $i.Name
        if ($i.PSIsContainer) { Copy-Tree $i.FullName $t }
        elseif ($i.Name -match $byproducts) { $script:dropped += $i.FullName.Substring($build.Length + 1) }
        else { Copy-Item -LiteralPath $i.FullName -Destination $t }
    }
}
if (-not (Test-Path -LiteralPath $vst3Dll)) { Die "$vst3Dll missing (built? tools\win\build.ps1)" }
if (-not (Test-Path -LiteralPath $exe)) { Die "$exe missing (built? tools\win\build.ps1)" }
New-Item -ItemType Directory -Force -Path (Join-Path $stage 'licences\cores') | Out-Null
Copy-Tree $vst3 (Join-Path $stage 'FM1VST.vst3')
$sa = Join-Path $stage 'Standalone'
New-Item -ItemType Directory -Force -Path $sa | Out-Null
Copy-Item -LiteralPath $exe -Destination $sa
Copy-Tree (Join-Path $saDir 'cores') (Join-Path $sa 'cores')
if (Test-Path -LiteralPath (Join-Path $saDir 'licenses')) { Copy-Tree (Join-Path $saDir 'licenses') (Join-Path $sa 'licenses') }
if ($script:dropped.Count) { Write-Host "package_release: left out (linker by-products): $(Join-Ids $script:dropped)" }

# ---- the bundles, checked (the staged copies: what the zip holds)
$sVst3 = Join-Path $stage 'FM1VST.vst3'
Check-Cores 'FM1VST.vst3' (Join-Path $sVst3 'Contents\Resources\cores')
Check-Cores 'Standalone' (Join-Path $sa 'cores')
$vVst3 = Check-Version 'FM1VST.vst3' (Join-Path $sVst3 'Contents\x86_64-win\FM1VST.vst3')
$vExe = Check-Version 'FM1VST.exe' (Join-Path $sa 'FM1VST.exe')
$nVst3 = Check-PEs 'FM1VST.vst3' $sVst3
$nSa = Check-PEs 'Standalone' $sa
foreach ($p in @(@('FM1VST.vst3', $nVst3), @('Standalone', $nSa))) {
    if ($p[1] -lt $ncores + 1) { Bad "$($p[0]): only $($p[1]) PE files" }
}
Check-Fails
Ok "FM1VST.vst3 ($vVst3) and FM1VST.exe ($vExe): the $ncores cores each, $($nVst3 + $nSa) PE files x64, importing Windows and the Visual C++ runtime only ($(Join-Ids (Sorted @($script:vcUsed.Keys))))"

Copy-Item -LiteralPath (Join-Path $root 'LICENSE') -Destination (Join-Path $stage 'LICENSE')
Write-Text (Join-Path $stage 'INSTALL-Windows.txt') ((Get-Content -Raw -Encoding utf8 (Join-Path $rel 'INSTALL-Windows.txt')) -replace '@VERSION@', $version) -Crlf

# ---- the licences, as tools/package_release.sh gathers them: each core's own files (LICENSE, LICENSING.md, CREDITS,
# NOTICE, LICENSES/ ..; its submodules' too, three levels down), RemoteFM1, JUCE and the SDKs it compiles in, Inter Tight
$lic = Join-Path $stage 'licences'
$prune = @('.git', 'build', 'node_modules', 'tools', 'video', 'LICENSES')
$licPat = '^(LICENSE|COPYING|NOTICE|LICENSING|CREDITS|ATTRIBUTION)'
function Find-LicenceFiles([string]$dir, [string]$relp, [int]$depth) {
    foreach ($i in Get-ChildItem -LiteralPath $dir -Force -ErrorAction SilentlyContinue) {
        $r = if ($relp) { "$relp\$($i.Name)" } else { $i.Name }
        if ($i.PSIsContainer) {
            if ($prune -contains $i.Name -or $depth -ge 3) { continue }
            Find-LicenceFiles $i.FullName $r ($depth + 1)
        } elseif ($i.Name -imatch $licPat) { $r }
    }
}
$rootN = Norm $root
$coreInfo = @{}
foreach ($c in $coreRows) {
    $id = $c[1]; $cver = $c[2]; $commit = $c[3]; $clic = $c[4]; $src = $c[6]
    $srcN = Norm $src
    $relp = if ($srcN.StartsWith("$rootN/", [StringComparison]::OrdinalIgnoreCase)) { $srcN.Substring($rootN.Length + 1) } else { $srcN }
    $url = "$(& git -C $root config -f .gitmodules --get "submodule.$relp.url" 2>$null)".Trim() -replace '\.git$', ''
    $d = Join-Path $lic "cores\$id"
    New-Item -ItemType Directory -Force -Path $d | Out-Null
    foreach ($f in @(Find-LicenceFiles $src '' 1)) {
        New-Item -ItemType Directory -Force -Path (Split-Path (Join-Path $d $f)) | Out-Null
        Copy-Item -LiteralPath (Join-Path $src $f) -Destination (Join-Path $d $f)
    }
    if (Test-Path -LiteralPath (Join-Path $src 'LICENSES')) { Copy-Tree (Join-Path $src 'LICENSES') (Join-Path $d 'LICENSES') }
    # (the texts a firmware's LICENSING.md names but its tree lacks: core-glue/<family>/licences/<id>/, Mini-Tone's)
    foreach ($sup in @(Get-Item -Path (Join-Path $root "core-glue\*\licences\$id") -ErrorAction SilentlyContinue |
                       Where-Object PSIsContainer | ForEach-Object FullName)) {
        New-Item -ItemType Directory -Force -Path (Join-Path $d 'LICENSES') | Out-Null
        $files = @(Get-ChildItem -LiteralPath $sup -File)
        foreach ($f in $files) { Copy-Item -LiteralPath $f.FullName -Destination (Join-Path $d 'LICENSES') }
        $supRel = (Norm $sup).Substring($rootN.Length + 1)
        Write-Text (Join-Path $d 'LICENSES\SUPPLIED-BY-FM1VST.txt') "Supplied by FM1VST (${supRel}): $(($files | ForEach-Object Name) -join ' ') `n" -Crlf
    }
    if (-not (Test-Path -LiteralPath (Join-Path $d 'LICENSE'))) { Bad "core ${id}: no LICENSE in $src" }
    $lm = Join-Path $src 'LICENSING.md'
    if (Test-Path -LiteralPath $lm) {
        $named = Sorted @([regex]::Matches((Get-Content -Raw -Encoding utf8 $lm), 'LICENSES/[A-Za-z0-9._-]*[A-Za-z0-9]') | ForEach-Object Value)
        foreach ($f in $named) {
            if (-not (Test-Path -LiteralPath (Join-Path $d $f))) { Bad "core ${id}: its LICENSING.md names $f, not in $src (supply it: core-glue/<family>/licences/$id/)" }
        }
    }
    $cname = $names[$id]
    Write-Text (Join-Path $d 'SOURCE.txt') "$cname $cver (${id}): $clic, $(if ($url) { $url } else { '?' }) at $commit`n" -Crlf
    $coreInfo[$id] = @{ name = $cname; ver = $cver; lic = $clic; url = $url; commit = $commit }
}
$defaultCore = Info 'default_core'
$defaultName = if ($names.ContainsKey($defaultCore)) { $names[$defaultCore] } else { $defaultCore }
foreach ($s in 'RemoteFM1', 'JUCE') { New-Item -ItemType Directory -Force -Path (Join-Path $lic $s) | Out-Null }
Copy-Item -LiteralPath (Join-Path $root 'remote\RemoteFM1\LICENSE') -Destination (Join-Path $lic 'RemoteFM1\LICENSE')
if (Test-Path -LiteralPath (Join-Path $root 'remote\RemoteFM1\LICENSING.md')) {
    Copy-Item -LiteralPath (Join-Path $root 'remote\RemoteFM1\LICENSING.md') -Destination (Join-Path $lic 'RemoteFM1')
}
Copy-Item -LiteralPath (Join-Path $root 'plugin\fonts\OFL.txt') -Destination (Join-Path $lic 'InterTight-OFL.txt')
$juce = Info 'juce_source'
if (-not $juce -or -not (Test-Path -LiteralPath (Join-Path $juce 'LICENSE.md'))) { Die "JUCE's LICENSE.md not found in '$juce'" }
Copy-Item -LiteralPath (Join-Path $juce 'LICENSE.md') -Destination (Join-Path $lic 'JUCE\LICENSE.md')
# (the AGPLv3 JUCE is used under: the FSF's text, kept in tools/release/)
Copy-Item -LiteralPath (Join-Path $rel 'AGPL-3.0.txt') -Destination (Join-Path $lic 'JUCE\AGPL-3.0.txt')
foreach ($p in @(@('modules/juce_audio_processors_headless/format_types/VST3_SDK/LICENSE.txt', 'VST3_SDK-LICENSE.txt'),
                 @('modules/juce_graphics/image_formats/pnglib/LICENSE', 'libpng-LICENSE.txt'),
                 @('modules/juce_graphics/unicode/sheenbidi/LICENSE', 'SheenBidi-LICENSE.txt'))) {
    $f = Join-Path $juce $p[0]
    if (Test-Path -LiteralPath $f) { Copy-Item -LiteralPath $f -Destination (Join-Path $lic "JUCE\$($p[1])") }
}
$juceV = Info 'juce_version'
Write-Text (Join-Path $lic 'README.txt') @"
What FM1VST $version is made of, and under which licence
=========================================================

FM1VST itself: GPL-3.0-only (..\LICENSE). Source: https://github.com/Quixotic7/FM1VST at the tag v$version, with
its submodules (git clone --recursive): the corresponding source of everything in this zip.

cores\<id>\      each bundled firmware core: its licence, its LICENSING.md / CREDITS / NOTICE files and LICENSES\
                 folder as its repository ships them, and SOURCE.txt (the repository and the commit it is built
                 from). AMB-1 is MPL-2.0 (cores\amb\LICENSE); JIANT FM's VOICE words are CMUdict, BSD-2-Clause
                 (cores\jiant\LICENSES\BSD-2-Clause-CMUdict.txt); the cores' fonts are under the SIL OFL 1.1 (their
                 LICENSES\OFL-*.txt). The plugin's About page shows each core's credits.
RemoteFM1\       libremotefm1 (Remote FM-1's host library), GPL-3.0.
JUCE\            the JUCE framework $juceV (LICENSE.md), used under its open-source licence, the AGPLv3: its
                 full text is AGPL-3.0.txt (https://www.gnu.org/licenses/agpl-3.0.html; GPL-3.0 section 13 allows
                 the combination), and the SDKs it compiles in: the VST3 SDK (MIT), libpng, SheenBidi.
InterTight-OFL.txt  the editor's type, Inter Tight (The Inter Project Authors), SIL Open Font License 1.1.

"@ -Crlf

# the README
$sb = [Text.StringBuilder]::new()
[void]$sb.AppendLine("FM1VST $version").AppendLine('=' * ("FM1VST $version").Length).AppendLine()
[void]$sb.AppendLine('The M-VAVE FM-1 as a plug-in: FM1VST runs FM-1 firmwares, each compiled from its own unmodified source, as')
[void]$sb.AppendLine('loadable cores, with the FM-1''s panel as the editor. VST3 and Standalone; Windows 10 or 11, x64. Installing:')
[void]$sb.AppendLine('INSTALL-Windows.txt (this build is not code-signed: it says what Windows shows and how to allow it).').AppendLine()
[void]$sb.AppendLine("The cores in this build (the default firmware: ${defaultName}):").AppendLine()
foreach ($id in $order) {
    $ci = $coreInfo[$id]
    [void]$sb.AppendLine(('  {0,-14} {1,-12} {2,-14} {3}' -f $ci.name, $ci.ver, $ci.lic, $ci.url).TrimEnd())
}
[void]$sb.AppendLine()
[void]$sb.AppendLine('Pick one in the settings sheet (the corner button) > Firmware. More cores: drop a .fm1core into')
[void]$sb.AppendLine('%APPDATA%\fm1emu\cores\.').AppendLine()
[void]$sb.AppendLine('Remote FM-1: a real FM-1 can be the panel of the core running in FM1VST (its keys, knobs and buttons play')
[void]$sb.AppendLine('it, its screen and LEDs show it). The unit needs the RemoteFM1 firmware: https://quixotic7.github.io/RemoteFM1/')
[void]$sb.AppendLine('(on Windows over MIDI SysEx only).').AppendLine()
[void]$sb.AppendLine('FM1VST is GPL-3.0-only (LICENSE); every part''s licence and credits are in licences\ (licences\README.txt).')
[void]$sb.AppendLine("Source: https://github.com/Quixotic7/FM1VST (tag v$version). FM1VST is independent of and unaffiliated")
[void]$sb.AppendLine('with M-VAVE.')
Write-Text (Join-Path $stage 'README.txt') $sb.ToString() -Crlf

# ---- no raw preset source (package_release.sh's rule: ChoralRoot and Melodee ship the CZ-1 and Prophet-5 presets
# compiled into the firmware only): no .syx, no cz1-factory / prophet5-factory file, none of the cores' .syx contents
$rawHashes = @{}
foreach ($c in $coreRows) {
    $src = $c[6]
    if (-not (Test-Path -LiteralPath $src)) { continue }
    foreach ($f in Get-ChildItem -LiteralPath $src -Recurse -File -Filter '*.syx' -Force -ErrorAction SilentlyContinue) {
        if ((Norm $f.FullName) -match '/(\.git|build|node_modules)/') { continue }
        $rawHashes[(Get-FileHash -Algorithm SHA256 -LiteralPath $f.FullName).Hash] = 1
    }
}
if ($rawHashes.Count -lt 2) { Bad "raw presets: only $($rawHashes.Count) .syx found in the cores' trees (the CZ-1 and Prophet-5 sets expected)" }
foreach ($f in Get-ChildItem -LiteralPath $stage -Recurse -File -Force) {
    $r = Norm $f.FullName.Substring($stage.Length + 1)
    if ($r -imatch '\.syx$|(^|/)cz1-factory/|(^|/)prophet5-factory/') { Bad "staging folder: raw preset source: $r" }
    elseif ($rawHashes.ContainsKey((Get-FileHash -Algorithm SHA256 -LiteralPath $f.FullName).Hash)) { Bad "staging folder: $r has a core's .syx content" }
}
Check-Fails
Ok "raw presets: no .syx, no cz1-factory / prophet5-factory file and none of the cores' $($rawHashes.Count) .syx contents in the release"

# ---- the zip, checked, and its checksum
$zip = Join-Path $Out "$name.zip"
Add-Type -AssemblyName System.IO.Compression.FileSystem
[IO.Compression.ZipFile]::CreateFromDirectory($stage, $zip, [IO.Compression.CompressionLevel]::Optimal, $true)
$za = [IO.Compression.ZipFile]::OpenRead($zip)
try { $listing = @($za.Entries | ForEach-Object FullName) } finally { $za.Dispose() }
if (@($listing | Where-Object { $_.Contains('\') }).Count) { Bad 'zip: entries with backslashes (pwsh 7 writes /)' }
foreach ($want in "$name/FM1VST.vst3/Contents/x86_64-win/FM1VST.vst3", "$name/Standalone/FM1VST.exe",
                  "$name/INSTALL-Windows.txt", "$name/README.txt", "$name/LICENSE", "$name/licences/README.txt",
                  "$name/licences/JUCE/LICENSE.md", "$name/licences/JUCE/AGPL-3.0.txt", "$name/licences/InterTight-OFL.txt") {
    if ($listing -cnotcontains $want) { Bad "zip: $want missing" }
}
foreach ($p in @(@('FM1VST.vst3', "^$([regex]::Escape($name))/FM1VST\.vst3/Contents/Resources/cores/[^/]+\.fm1core$"),
                 @('Standalone', "^$([regex]::Escape($name))/Standalone/cores/[^/]+\.fm1core$"))) {
    $n = @($listing | Where-Object { $_ -cmatch $p[1] }).Count
    if ($n -ne $ncores) { Bad "zip: $($p[0]) holds $n cores, not $ncores" }
}
foreach ($g in $gated) {
    if (@($listing | Where-Object { $_.EndsWith("/$g.fm1core") -or $_.Contains("/cores/$g/") }).Count) { Bad "zip: the gated core $g is in it" }
}
if (@($listing | Where-Object { $_ -imatch '(^|/)(Thumbs\.db|desktop\.ini|\.DS_Store)$|\.(lib|exp|pdb|ilk)$' }).Count) { Bad 'zip: litter (Thumbs.db, desktop.ini, linker by-products) in it' }
if (@($listing | Where-Object { $_ -imatch '\.syx$|/cz1-factory/|/prophet5-factory/' }).Count) { Bad 'zip: raw preset sources in it' }
Check-Fails
$hash = (Get-FileHash -Algorithm SHA256 -LiteralPath $zip).Hash.ToLowerInvariant()
$size = '{0:N1} MB' -f ((Get-Item -LiteralPath $zip).Length / 1MB)
Ok "zip: $zip ($size, $($listing.Count) entries), VST3 + Standalone x $ncores cores, no gated core"
Write-Text (Join-Path $Out 'SHA256SUMS-Windows') "$hash  $name.zip`n"

# ---- the Windows part of the release notes (release.yml's publish job puts it after the macOS intro)
$vcList = Join-Ids (Sorted @($script:vcUsed.Keys))
Write-Text (Join-Path $Out 'RELEASE-NOTES-Windows.md') @"
### Windows

FM1VST $version for Windows 10 or 11 (x64): VST3 and Standalone in ``$name.zip`` (with the licences). The cores
are the same as on macOS (the table below).

- **VST3:** copy the ``FM1VST.vst3`` folder into ``%LOCALAPPDATA%\Programs\Common\VST3`` (for you only, no
  administrator) or ``C:\Program Files\Common Files\VST3`` (every user), then rescan plug-ins in the host.
- **Standalone:** the ``Standalone`` folder anywhere; ``FM1VST.exe`` needs its ``cores`` folder beside it.
- **Not code-signed.** Unblock the zip before extracting it (right-click > Properties > Unblock), or SmartScreen stops
  ``FM1VST.exe`` with "Windows protected your PC": More info > Run anyway.
- Needs the Microsoft Visual C++ Redistributable (x64; most machines with a DAW have it): https://aka.ms/vs/17/release/vc_redist.x64.exe
- Not on Windows yet: video recording and Show to editors (macOS only); Remote FM-1 runs over SysEx only.
  ``INSTALL-Windows.txt`` in the zip has the details.

"@
Write-Host "package_release: the Visual C++ runtime imported: $vcList"
Ok "release notes: $(Join-Path $Out 'RELEASE-NOTES-Windows.md')"
Write-Output $zip
