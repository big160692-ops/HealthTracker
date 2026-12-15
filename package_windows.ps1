<#>
.SYNOPSIS
    HealthTracker Windows packaging script

.DESCRIPTION
    Creates a portable distribution package or installer for Windows.
    Requires: windeployqt (from Qt), optionally Inno Setup for installer.

.PARAMETER BuildDir
    Path to build directory (default: build)

.PARAMETER QtPath
    Path to Qt6 installation for windeployqt

.PARAMETER CreateInstaller
    Create Inno Setup installer instead of portable zip

.EXAMPLE
    .\package_windows.ps1 -BuildDir build -QtPath "C:\Qt\6.8.3\mingw_64"

.EXAMPLE
    .\package_windows.ps1 -CreateInstaller
#>

param(
    [string]$BuildDir = 'build',
    [string]$QtPath = 'C:\Qt\6.8.3\mingw_64',
    [switch]$CreateInstaller
)

$ErrorActionPreference = 'Stop'

$projectDir = Split-Path -Parent $MyInvocation.MyCommand.Definition
$fullBuildDir = Join-Path $projectDir $BuildDir
$deployDir = Join-Path $projectDir 'HealthTracker-portable'

Write-Host "=========================================" -ForegroundColor Cyan
Write-Host "HealthTracker Windows Packaging" -ForegroundColor Cyan
Write-Host "=========================================" -ForegroundColor Cyan

# Check for windeployqt
$windeployqt = Join-Path $QtPath 'bin\windeployqt.exe'
if (-not (Test-Path $windeployqt)) {
    Write-Error "ERROR: windeployqt not found at $windeployqt"
    exit 1
}

# Check build exists
$exePath = Join-Path $fullBuildDir 'HealthTracker.exe'
if (-not (Test-Path $exePath)) {
    Write-Error "ERROR: HealthTracker.exe not found at $exePath"
    Write-Error "Run .\build.ps1 first"
    exit 1
}

# Clean and create deploy directory
if (Test-Path $deployDir) {
    Remove-Item -Recurse -Force $deployDir
}
New-Item -ItemType Directory -Force -Path $deployDir | Out-Null

# Copy executable
Copy-Item $exePath $deployDir

# Copy executable (single-executable build: the Python API is embedded
# in HealthTracker.exe, so no separate API exe or backend folder ships)
Write-Host "Running windeployqt..." -ForegroundColor Green
Set-Location $deployDir
& $windeployqt --release --no-translations .\HealthTracker.exe

# Verify deployment
Write-Host "Verifying deployment..." -ForegroundColor Green
$requiredDlls = @(
    'Qt6Core.dll',
    'Qt6Gui.dll',
    'Qt6Widgets.dll',
    'Qt6Network.dll',
    'Qt6Svg.dll'
)

foreach ($dll in $requiredDlls) {
    if (-not (Test-Path (Join-Path $deployDir $dll))) {
        Write-Warning "Missing DLL: $dll"
    }
}

# Check platforms plugin
$platformsDir = Join-Path $deployDir 'platforms'
if (-not (Test-Path (Join-Path $platformsDir 'qwindows.dll'))) {
    Write-Warning "Missing platforms/qwindows.dll"
}

# Create README for distribution
$readme = @"
HealthTracker - Local Health Tracking App
=========================================

This is a portable distribution of HealthTracker.

Requirements:
- Windows 10/11 (64-bit)
- No installation required - just run HealthTracker.exe

The app includes:
- HealthTracker.exe - Main application (Python API embedded; single executable)
- Qt6 runtime libraries

To run:
1. Extract this archive to any folder
2. Double-click HealthTracker.exe

Data is stored locally in %APPDATA%\HealthTracker\health_data.json

For source code and documentation, visit the project repository.
"@
$readme | Out-File -FilePath (Join-Path $deployDir 'README.txt') -Encoding UTF8

if ($CreateInstaller) {
    # Create Inno Setup script
    $issPath = Join-Path $projectDir 'HealthTracker.iss'
    $issContent = @"
#define MyAppName "HealthTracker"
#define MyAppVersion "1.0.0"
#define MyAppPublisher "HealthTracker Team"
#define MyAppURL "https://github.com/healthtracker"
#define MyAppExeName "HealthTracker.exe"

[Setup]
AppId={{{(New-Guid).Guid}}}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
AppSupportURL={#MyAppURL}
AppUpdatesURL={#MyAppURL}
DefaultDirName={autopf}\{#MyAppName}
DisableProgramGroupPage=yes
OutputDir=$projectDir
OutputBaseFilename=HealthTracker-{#MyAppVersion}-windows-setup
SetupIconFile=$projectDir\icon.ico
Compression=lzma
SolidCompression=yes
WizardStyle=modern

[Files]
Source: "$deployDir\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{commondesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"
Name: "{userappdata}\Microsoft\Internet Explorer\Quick Launch\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "{cm:LaunchProgram,{#StringChange(MyAppName, '&', '&&')}}"; Flags: nowait postinstall skipifsilent
"@
    $issContent | Out-File -FilePath $issPath -Encoding UTF8
    
    Write-Host "Inno Setup script created at $issPath" -ForegroundColor Green
    Write-Host "To build installer, run: iscc $issPath" -ForegroundColor Yellow
} else {
    # Create portable zip
    $zipPath = Join-Path $projectDir "HealthTracker-windows-portable.zip"
    if (Test-Path $zipPath) { Remove-Item $zipPath }
    
    Write-Host "Creating portable zip..." -ForegroundColor Green
    Compress-Archive -Path (Join-Path $deployDir '*') -DestinationPath $zipPath -Force
    
    Write-Host ""
    Write-Host "=========================================" -ForegroundColor Cyan
    Write-Host "Portable package created!" -ForegroundColor Cyan
    Write-Host "Location: $zipPath" -ForegroundColor Cyan
    Write-Host "=========================================" -ForegroundColor Cyan
}