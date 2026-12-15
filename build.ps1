<#>
.SYNOPSIS
    HealthTracker cross-platform build script for Windows

.DESCRIPTION
    Builds the HealthTracker Qt6/C++ application with Python backend on Windows.
    Requires: CMake, Ninja, Qt6 (with MinGW or MSVC), Python 3.10+

.PARAMETER BuildType
    Build configuration: Debug or Release (default: Release)

.PARAMETER Clean
    Clean build directory before building

.PARAMETER QtPath
    Path to Qt6 installation (e.g., C:\Qt\6.8.3\mingw_64)

.PARAMETER Compiler
    C++ compiler to use: mingw or msvc (default: mingw)

.PARAMETER SingleExe
    Build the Python API with PyInstaller, embed it into HealthTracker.exe,
    remove the obsolete separate API/variant executables, and copy the one
    resulting HealthTracker.exe to the project root (Qt runtime DLLs are
    deployed beside it). This is the single-executable build.

.EXAMPLE
    .\build.ps1 -BuildType Release -QtPath "C:\Qt\6.8.3\mingw_64"

.EXAMPLE
    .\build.ps1 -SingleExe -BuildType Release -QtPath "C:\Qt\6.8.3\mingw_64"

.EXAMPLE
    .\build.ps1 -Clean -Compiler msvc -QtPath "C:\Qt\6.8.3\msvc2022_64"
#>

param(
    [ValidateSet('Debug', 'Release')]
    [string]$BuildType = 'Release',

    [switch]$Clean,

    [string]$QtPath = 'C:\Qt\6.8.3\mingw_64',

    [ValidateSet('mingw', 'msvc')]
    [string]$Compiler = 'mingw',

    [switch]$SingleExe
)

$ErrorActionPreference = 'Stop'

$projectDir = Split-Path -Parent $MyInvocation.MyCommand.Definition
$buildDir = Join-Path $projectDir 'build'

Write-Host "=========================================" -ForegroundColor Cyan
Write-Host "HealthTracker Build Script (Windows)" -ForegroundColor Cyan
Write-Host "Build Type: $BuildType" -ForegroundColor Cyan
Write-Host "Compiler: $Compiler" -ForegroundColor Cyan
Write-Host "Qt Path: $QtPath" -ForegroundColor Cyan
Write-Host "=========================================" -ForegroundColor Cyan

# Check for required tools
function Check-Tool {
    param([string]$Name, [string]$Command)
    if (-not (Get-Command $Command -ErrorAction SilentlyContinue)) {
        Write-Error "ERROR: $Name not found. Please install $Name and ensure it's in PATH."
        exit 1
    }
}

# Obsolete per-milestone/separate-API executables from older builds.
function Remove-LegacyExecutables {
    param([string[]]$ExtraNames = @())
    $names = @('HealthTracker-History.exe', 'HealthTracker-Milestone.exe') + $ExtraNames
    foreach ($dir in @($projectDir, $buildDir)) {
        foreach ($name in $names) {
            $path = Join-Path $dir $name
            if (Test-Path $path) {
                Write-Host "Removing obsolete executable: $path" -ForegroundColor Yellow
                Remove-Item -LiteralPath $path -Force
            }
        }
    }
}

Check-Tool 'CMake' 'cmake'
Check-Tool 'Ninja' 'ninja'
Check-Tool 'Python' 'python'

# Verify Qt path
if (-not (Test-Path $QtPath)) {
    Write-Error "ERROR: Qt path not found: $QtPath"
    exit 1
}

$qtCmakePath = Join-Path $QtPath 'lib\cmake\Qt6'
if (-not (Test-Path $qtCmakePath)) {
    Write-Warning "Qt6 CMake config not found at $qtCmakePath"
    Write-Warning "Make sure you have Qt6 Widgets, Network, and Svg modules installed."
}

# Single-executable build: stage the Python API for CMake to embed.
if ($SingleExe) {
    Write-Host "Building embedded Python API (build_python_api.py)..." -ForegroundColor Green
    python (Join-Path $projectDir 'build_python_api.py')
    if ($LASTEXITCODE -ne 0) {
        Write-Error "ERROR: Building the embedded Python API failed."
        exit 1
    }
    Remove-LegacyExecutables -ExtraNames @(
        'HealthTrackerAPI.exe', 'HealthTrackerAPI-history.exe', 'HealthTrackerAPI-milestone.exe')
} else {
    Remove-LegacyExecutables
}

# Clean build directory if requested
if ($Clean) {
    Write-Host "Cleaning build directory..." -ForegroundColor Yellow
    if (Test-Path $buildDir) {
        Remove-Item -Recurse -Force $buildDir
    }
}

# Create build directory
New-Item -ItemType Directory -Force -Path $buildDir | Out-Null
Set-Location $buildDir

# Configure with CMake
Write-Host "Configuring with CMake..." -ForegroundColor Green

$cmakeArgs = @(
    '-G', 'Ninja',
    "-DCMAKE_BUILD_TYPE=$BuildType",
    "-DCMAKE_PREFIX_PATH=$QtPath"
)

if ($Compiler -eq 'mingw') {
    # MinGW ships under <QtRoot>\Tools (sibling of the version dir, e.g.
    # C:\Qt\Tools\mingw1310_64 for Qt at C:\Qt\6.8.3\mingw_64).
    $toolsDir = Join-Path (Split-Path (Split-Path $QtPath -Parent) -Parent) 'Tools'
    $gccPath = Get-ChildItem -LiteralPath $toolsDir -Directory -Filter 'mingw*' -ErrorAction SilentlyContinue |
        ForEach-Object { Join-Path $_.FullName 'bin\g++.exe' } |
        Where-Object { Test-Path $_ } |
        Select-Object -First 1
    if ($gccPath) {
        $cmakeArgs += "-DCMAKE_CXX_COMPILER=$gccPath"
        # MinGW's assembler/linker are located via PATH; without this the
        # CMake compiler test fails when launched from a plain shell.
        $env:PATH = "$(Split-Path $gccPath -Parent);$(Join-Path $QtPath 'bin');" + $env:PATH
    } else {
        Write-Warning "MinGW g++.exe not found under $toolsDir"
        Write-Warning "Make sure MinGW is installed via Qt Maintenance Tool."
    }
}

cmake $projectDir @cmakeArgs
if ($LASTEXITCODE -ne 0) {
    Write-Error "ERROR: CMake configuration failed."
    exit 1
}

# Build
Write-Host "Building..." -ForegroundColor Green
cmake --build . --config $BuildType --parallel
if ($LASTEXITCODE -ne 0) {
    Write-Error "ERROR: CMake build failed."
    exit 1
}

if ($SingleExe) {
    $builtExe = Join-Path $buildDir 'HealthTracker.exe'
    $rootExe = Join-Path $projectDir 'HealthTracker.exe'
    $running = Get-Process -Name 'HealthTracker' -ErrorAction SilentlyContinue |
        Where-Object { $_.Path -eq $rootExe }
    if ($running) {
        Write-Warning "HealthTracker.exe is running from the project root; close it and re-copy manually:"
        Write-Warning "  Copy-Item '$builtExe' '$rootExe' -Force"
    } else {
        Copy-Item -LiteralPath $builtExe -Destination $rootExe -Force
        $deployQt = Join-Path $QtPath 'bin\windeployqt.exe'
        if (Test-Path $deployQt) {
            & $deployQt --release --no-translations $rootExe | Out-Null
        }
        Write-Host "Single executable (Python API embedded): $rootExe" -ForegroundColor Cyan
    }
}

Write-Host ""
Write-Host "=========================================" -ForegroundColor Cyan
Write-Host "Build successful!" -ForegroundColor Cyan
Write-Host "Executable: $buildDir\HealthTracker.exe" -ForegroundColor Cyan
Write-Host "=========================================" -ForegroundColor Cyan

# Run Python tests
$testPath = Join-Path $projectDir 'backend\test_health_api.py'
if (Test-Path $testPath) {
    Write-Host ""
    Write-Host "Running Python backend tests..." -ForegroundColor Green
    Set-Location $projectDir
    python -m unittest discover -s backend -p "test_*.py" -v
}

Write-Host ""
Write-Host "To run HealthTracker:" -ForegroundColor Yellow
if ($SingleExe) {
    Write-Host "  $projectDir\HealthTracker.exe" -ForegroundColor Yellow
} else {
    Write-Host "  cd $buildDir" -ForegroundColor Yellow
    Write-Host "  .\HealthTracker.exe" -ForegroundColor Yellow
}
Write-Host ""
Write-Host "To deploy Qt libraries (run from Qt Developer Command Prompt):" -ForegroundColor Yellow
Write-Host "  windeployqt --release --no-translations $buildDir\HealthTracker.exe" -ForegroundColor Yellow
Write-Host ""
Write-Host "To build the single-executable version (Python API embedded, no separate API exe):" -ForegroundColor Yellow
Write-Host "  .\build.ps1 -SingleExe" -ForegroundColor Yellow