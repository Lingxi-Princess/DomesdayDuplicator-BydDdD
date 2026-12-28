# Assemble the BydDdD 3.2.0 Windows enhanced edition into a self-contained folder
# and zip. The build itself follows the upstream Windows workflow (MSYS2
# UCRT64); this script only stages what CMake already built and the two audio
# backends supplied with the source material.
[CmdletBinding()]
param(
    [string]$BuildDir = "",
    [string]$MSYS2Root = $env:MSYS2_ROOT,
    [string]$FfmpegSource = $env:FFMPEG_SOURCE,
    [string]$FmediaSource = $env:FMEDIA_SOURCE,
    [string]$DistRoot = "",
    [switch]$SkipZip
)

$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$workspaceRoot = Split-Path -Parent $projectRoot

if (-not $BuildDir) { $BuildDir = Join-Path $projectRoot 'ddd-gui\build-ucrt' }
if (-not $MSYS2Root) {
    if (Test-Path -LiteralPath 'C:\msys64') { $MSYS2Root = 'C:\msys64' }
    else { throw 'Pass -MSYS2Root (for example C:\msys64) or set MSYS2_ROOT.' }
}
if (-not $FfmpegSource) {
    $FfmpegSource = Join-Path $workspaceRoot 'deps\ffmpeg-master-latest-win64-gpl-shared'
}
if (-not $FmediaSource) {
    $FmediaSource = Join-Path $workspaceRoot 'deps\fmedia'
}
if (-not $DistRoot) { $DistRoot = Join-Path $workspaceRoot 'dist' }

$bin = Join-Path $BuildDir 'bin'
$ucrtBin = Join-Path $MSYS2Root 'ucrt64\bin'
$stage = Join-Path $DistRoot 'BydDdD-3.2.0-Enhanced'
$zipPath = Join-Path $DistRoot 'BydDdD-3.2.0-Enhanced-win64.zip'

$required = @(
    (Join-Path $bin 'ddd-gui.exe'),
    (Join-Path $bin 'ddd-update.exe'),
    (Join-Path $bin 'ddd-jtag.exe'),
    (Join-Path $FfmpegSource 'bin\ffmpeg.exe'),
    (Join-Path $FfmpegSource 'bin\ffprobe.exe'),
    (Join-Path $FmediaSource 'fmedia.exe'),
    (Join-Path $ucrtBin 'windeployqt6.exe')
)
foreach ($file in $required) {
    if (-not (Test-Path -LiteralPath $file)) { throw "Missing build input: $file" }
}

# Never remove anything except the clearly identified staging directory below
# the dist root. Resolve both paths so a relative or mistyped DistRoot cannot
# turn this into a wider delete.
New-Item -ItemType Directory -Path $DistRoot -Force | Out-Null
$distFull = [IO.Path]::GetFullPath($DistRoot).TrimEnd('\')
$stageFull = [IO.Path]::GetFullPath($stage)
if (-not $stageFull.StartsWith($distFull + '\', [StringComparison]::OrdinalIgnoreCase) -or
    (Split-Path -Leaf $stageFull) -ne 'BydDdD-3.2.0-Enhanced') {
    throw "Refusing to clean an unexpected staging path: $stageFull"
}
if (Test-Path -LiteralPath $stageFull) {
    Remove-Item -LiteralPath $stageFull -Recurse -Force
}
New-Item -ItemType Directory -Path $stageFull -Force | Out-Null

# The application, under its display name. The CMake target stays ddd-gui so
# the upstream tests and scripts that name that binary are unchanged.
Copy-Item -LiteralPath (Join-Path $bin 'ddd-gui.exe') -Destination (Join-Path $stageFull 'BydDdD.exe')
Copy-Item -LiteralPath (Join-Path $bin 'ddd-update.exe') -Destination (Join-Path $stageFull 'ddd-update.exe')
Copy-Item -LiteralPath (Join-Path $bin 'ddd-jtag.exe') -Destination (Join-Path $stageFull 'ddd-jtag.exe')

# Qt libraries and plugins. Qt's translations are embedded in the application;
# windeployqt should not add a separate translations folder.
$previousNativePreference = $PSNativeCommandUseErrorActionPreference
$PSNativeCommandUseErrorActionPreference = $false
$oldPath = $env:PATH
$env:PATH = "$ucrtBin;$oldPath"
$previousErrorPreference = $ErrorActionPreference
$deployExit = 0
try {
    # Windows PowerShell turns each line windeployqt writes to stderr into an
    # ErrorRecord. Its dxcompiler warning is harmless, so stderr is collected
    # under Continue and the process exit code is what decides success.
    $ErrorActionPreference = 'Continue'
    $deployOutput = & (Join-Path $ucrtBin 'windeployqt6.exe') --release --no-translations `
        --no-system-d3d-compiler --no-opengl-sw --no-compiler-runtime `
        --dir $stageFull (Join-Path $stageFull 'BydDdD.exe') 2>&1
    $deployExit = $LASTEXITCODE
    $deployOutput | ForEach-Object { Write-Host "$_" }
} finally {
    $ErrorActionPreference = $previousErrorPreference
    $env:PATH = $oldPath
    if ($null -ne $previousNativePreference) {
        $PSNativeCommandUseErrorActionPreference = $previousNativePreference
    }
}
if ($deployExit -ne 0) { throw "windeployqt6 failed with exit code $deployExit" }

# GCC's runtime DLLs. windeployqt has a --compiler-runtime switch for MSVC
# runtimes; the UCRT64 build needs these three copied explicitly.
foreach ($dll in 'libgcc_s_seh-1.dll', 'libstdc++-6.dll', 'libwinpthread-1.dll') {
    Copy-Item -LiteralPath (Join-Path $ucrtBin $dll) -Destination (Join-Path $stageFull $dll) -Force
}

# FFmpeg: the command-line recorder, ffprobe for verification, and every shared
# DLL in its bin directory. ffplay is deliberately not shipped: it is unrelated
# to this application and adds a large SDL dependency.
$ffmpegStage = Join-Path $stageFull 'ffmpeg\bin'
New-Item -ItemType Directory -Path $ffmpegStage -Force | Out-Null
Get-ChildItem -LiteralPath (Join-Path $FfmpegSource 'bin') -File |
    Where-Object { $_.Extension -eq '.dll' -or $_.Name -in @('ffmpeg.exe', 'ffprobe.exe') } |
    ForEach-Object { Copy-Item -LiteralPath $_.FullName -Destination (Join-Path $ffmpegStage $_.Name) -Force }
Copy-Item -LiteralPath (Join-Path $FfmpegSource 'LICENSE.txt') -Destination (Join-Path $stageFull 'ffmpeg\LICENSE.txt') -Force

# fmedia: the recorder resolves its mod/ libraries beside its executable.
Copy-Item -LiteralPath $FmediaSource -Destination (Join-Path $stageFull 'fmedia') -Recurse -Force

Copy-Item -LiteralPath (Join-Path $projectRoot 'README-Windows-Enhanced.md') -Destination (Join-Path $stageFull 'README.md') -Force
Copy-Item -LiteralPath (Join-Path $projectRoot 'REFERENCE-BUILD.md') -Destination (Join-Path $stageFull 'REFERENCE-BUILD.md') -Force
Copy-Item -LiteralPath (Join-Path $projectRoot 'THIRD-PARTY-NOTICES.md') -Destination (Join-Path $stageFull 'THIRD-PARTY-NOTICES.md') -Force
Copy-Item -LiteralPath (Join-Path $projectRoot 'LICENSE') -Destination (Join-Path $stageFull 'LICENSE.txt') -Force
$snapshots = Join-Path $projectRoot 'docs\windows-enhanced'
if (Test-Path -LiteralPath $snapshots) {
    New-Item -ItemType Directory -Path (Join-Path $stageFull 'docs') -Force | Out-Null
    Copy-Item -LiteralPath $snapshots -Destination (Join-Path $stageFull 'docs\windows-enhanced') -Recurse -Force
}

foreach ($relative in @('BydDdD.exe', 'Qt6Core.dll', 'Qt6Widgets.dll',
    'platforms\qwindows.dll', 'ffmpeg\bin\ffmpeg.exe', 'fmedia\fmedia.exe',
    'README.md', 'LICENSE.txt')) {
    if (-not (Test-Path -LiteralPath (Join-Path $stageFull $relative))) {
        throw "Staged package is missing $relative"
    }
}

$totalBytes = (Get-ChildItem -LiteralPath $stageFull -Recurse -File |
    Measure-Object -Property Length -Sum).Sum
Write-Host ("Staged {0} ({1:N1} MB)" -f $stageFull, ($totalBytes / 1MB))

if (-not $SkipZip) {
    if (Test-Path -LiteralPath $zipPath) { Remove-Item -LiteralPath $zipPath -Force }
    Compress-Archive -LiteralPath $stageFull -DestinationPath $zipPath -CompressionLevel Optimal
    $zipInfo = Get-Item -LiteralPath $zipPath
    Write-Host ("Created {0} ({1:N1} MB)" -f $zipInfo.FullName, ($zipInfo.Length / 1MB))
}
