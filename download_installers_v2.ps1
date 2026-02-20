# PureVoice Installer Downloader (ASCII version)
# This script helps download required installers to the current folder.

$ErrorActionPreference = "Stop"
Write-Host "Downloading installers... Please wait." -ForegroundColor Cyan

# 1. Download Go
Write-Host "1. Downloading Go (go1.21.6.windows-amd64.msi)..." -ForegroundColor Yellow
try {
    Invoke-WebRequest -Uri "https://go.dev/dl/go1.21.6.windows-amd64.msi" -OutFile "go_installer.msi"
    Write-Host "   [SUCCESS] Saved as go_installer.msi" -ForegroundColor Green
} catch {
    Write-Host "   [FAILED] Could not download Go. Please visit https://go.dev/dl/" -ForegroundColor Red
}

# 2. Download CMake
Write-Host "2. Downloading CMake (cmake-3.28.1-windows-x86_64.msi)..." -ForegroundColor Yellow
try {
    Invoke-WebRequest -Uri "https://github.com/Kitware/CMake/releases/download/v3.28.1/cmake-3.28.1-windows-x86_64.msi" -OutFile "cmake_installer.msi"
    Write-Host "   [SUCCESS] Saved as cmake_installer.msi" -ForegroundColor Green
} catch {
    Write-Host "   [FAILED] Could not download CMake. Please visit https://cmake.org/download/" -ForegroundColor Red
}

# 3. Download Visual Studio Installer
Write-Host "3. Downloading Visual Studio Installer (vs_community.exe)..." -ForegroundColor Yellow
try {
    Invoke-WebRequest -Uri "https://c.s-microsoft.com/bundles/vs/2022/community/vs_community.exe" -OutFile "vs_installer.exe"
    Write-Host "   [SUCCESS] Saved as vs_installer.exe" -ForegroundColor Green
} catch {
    Write-Host "   [FAILED] Could not download VS Installer. Please visit https://visualstudio.microsoft.com/vs/community/" -ForegroundColor Red
}

Write-Host ""
Write-Host "Download Complete!" -ForegroundColor Cyan
Write-Host "Please find and run these files in your folder:" -ForegroundColor White
Write-Host "1. go_installer.msi (Install with defaults)"
Write-Host "2. cmake_installer.msi (Select 'Add CMake to system PATH')"
Write-Host "3. vs_installer.exe (Select 'Desktop development with C++')"
Write-Host ""
Write-Host "After installation, please RESTART your computer again." -ForegroundColor Yellow
