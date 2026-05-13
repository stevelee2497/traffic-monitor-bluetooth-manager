# ============================================================
#  Build script for BluetoothMonitor TrafficMonitor plugin
#  Uses VS 2019 Build Tools
# ============================================================

$ErrorActionPreference = "Stop"

$ProjectDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$BuildDir = Join-Path $ProjectDir "build"
$PluginDir = "C:\Users\quoc.tran\Downloads\TrafficMonitor_V1.85.1_x64\TrafficMonitor\plugins"
$VcVarsAll = "C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvarsall.bat"

if (-not (Test-Path $VcVarsAll)) {
    Write-Error "ERROR: Could not find vcvarsall.bat at: $VcVarsAll"
    exit 1
}

# Create build directory
if (-not (Test-Path $BuildDir)) {
    New-Item -ItemType Directory -Path $BuildDir | Out-Null
}

Write-Host "Setting up MSVC x64 environment and compiling..." -ForegroundColor Cyan

# Find Windows 10 SDK - prefer NuGet package (no admin needed), fallback to system install
$sdkRoot = "C:\Program Files (x86)\Windows Kits\10"
$nugetSdkCpp = Join-Path $BuildDir "packages\Microsoft.Windows.SDK.CPP.10.0.22621.755\c"
$nugetSdkX64 = Join-Path $BuildDir "packages\Microsoft.Windows.SDK.CPP.x64.10.0.22621.755\c"
$sdkIncludes = ""
$sdkLibs = ""

if ((Test-Path "$nugetSdkCpp\Include\10.0.22621.0\um\Windows.h")) {
    # NuGet SDK found
    $sdkVer = "10.0.22621.0"
    $sdkIncludes = "$nugetSdkCpp\Include\$sdkVer\ucrt;$nugetSdkCpp\Include\$sdkVer\um;$nugetSdkCpp\Include\$sdkVer\shared;$nugetSdkCpp\Include\$sdkVer\winrt"
    $sdkLibs = "$nugetSdkX64\ucrt\x64;$nugetSdkX64\um\x64"
    Write-Host "  Found NuGet Windows SDK $sdkVer" -ForegroundColor Gray
} elseif (Test-Path "$sdkRoot\Include") {
    $sdkVer = (Get-ChildItem "$sdkRoot\Include" -Directory | Sort-Object Name -Descending | Select-Object -First 1).Name
    if ($sdkVer) {
        $sdkIncludes = "$sdkRoot\Include\$sdkVer\ucrt;$sdkRoot\Include\$sdkVer\um;$sdkRoot\Include\$sdkVer\shared;$sdkRoot\Include\$sdkVer\winrt"
        $sdkLibs = "$sdkRoot\Lib\$sdkVer\ucrt\x64;$sdkRoot\Lib\$sdkVer\um\x64"
        Write-Host "  Found System Windows SDK $sdkVer" -ForegroundColor Gray
    }
} else {
    Write-Error "ERROR: Windows SDK not found. Run: nuget install Microsoft.Windows.SDK.CPP -OutputDirectory build\packages"
    exit 1
}

# Build command: call vcvarsall then compile, with fallback SDK paths
$buildCmd = @"
@echo off
call "$VcVarsAll" x64 >nul 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo vcvarsall failed
    exit /b 1
)
if "$sdkIncludes" NEQ "" (
    set "INCLUDE=%INCLUDE%;$sdkIncludes"
    set "LIB=%LIB%;$sdkLibs"
)
echo MSVC environment ready.
echo Compiling...
cl.exe /nologo /EHsc /std:c++17 /O2 /DUNICODE /D_UNICODE /DWIN32_LEAN_AND_MEAN /I"$ProjectDir\include" /I"$ProjectDir\src" /LD "$ProjectDir\src\dllmain.cpp" "$ProjectDir\src\BluetoothManager.cpp" "$ProjectDir\src\BluetoothDeviceItem.cpp" "$ProjectDir\src\BluetoothPlugin.cpp" /Fe:"$BuildDir\BluetoothMonitor.dll" /Fo:"$BuildDir\\" /link /DLL bthprops.lib setupapi.lib cfgmgr32.lib user32.lib gdi32.lib
"@

# Write temp batch file and execute it
$tempBat = Join-Path $BuildDir "_build_temp.bat"
$buildCmd | Out-File -FilePath $tempBat -Encoding ASCII

$process = Start-Process -FilePath "cmd.exe" -ArgumentList "/c", "`"$tempBat`"" -Wait -PassThru -NoNewWindow
$exitCode = $process.ExitCode

# Clean up
Remove-Item $tempBat -ErrorAction SilentlyContinue
Remove-Item (Join-Path $BuildDir "*.obj") -ErrorAction SilentlyContinue
Remove-Item (Join-Path $BuildDir "*.exp") -ErrorAction SilentlyContinue

if ($exitCode -ne 0) {
    Write-Host "`nBUILD FAILED! (exit code: $exitCode)" -ForegroundColor Red
    exit 1
}

$dllPath = Join-Path $BuildDir "BluetoothMonitor.dll"
if (-not (Test-Path $dllPath)) {
    Write-Host "`nBUILD FAILED! DLL not found at: $dllPath" -ForegroundColor Red
    exit 1
}

Write-Host "`n============================================================" -ForegroundColor Green
Write-Host "  BUILD SUCCEEDED!" -ForegroundColor Green
Write-Host "  Output: $dllPath" -ForegroundColor Green

# Deploy to TrafficMonitor plugins folder
if (Test-Path $PluginDir) {
    Copy-Item $dllPath -Destination $PluginDir -Force
    Write-Host "  Copied to: $PluginDir\BluetoothMonitor.dll" -ForegroundColor Green
    Write-Host "  Restart TrafficMonitor to load the plugin." -ForegroundColor Yellow
} else {
    Write-Host "  WARNING: Plugin dir not found: $PluginDir" -ForegroundColor Yellow
}
Write-Host "============================================================" -ForegroundColor Green
