# PureVoice Development Tools Installer
# This script uses Windows Package Manager (winget) to install required tools.

Write-Host "==========================================" -ForegroundColor Cyan
Write-Host "   PureVoice Tools Installer" -ForegroundColor Cyan
Write-Host "==========================================" -ForegroundColor Cyan
Write-Host ""
Write-Host "Note: You may see User Account Control (UAC) prompts requesting permission to install software." -ForegroundColor Yellow
Write-Host "Please click 'Yes' to allow the installation to proceed." -ForegroundColor Yellow
Write-Host ""

# 1. Install Go
Write-Host "[1/3] Installing Go Programming Language..." -ForegroundColor Cyan
try {
    winget install -e --id GoLang.Go --scope machine --accept-source-agreements --accept-package-agreements
    if ($LASTEXITCODE -eq 0) { Write-Host "Go installed successfully." -ForegroundColor Green }
} catch {
    Write-Host "Failed to install Go. You may need to install it manually from https://go.dev/dl/" -ForegroundColor Red
}
Write-Host ""

# 2. Install CMake
Write-Host "[2/3] Installing CMake..." -ForegroundColor Cyan
try {
    # Install CMake and add to PATH for all users
    winget install -e --id Kitware.CMake --scope machine --accept-source-agreements --accept-package-agreements
    if ($LASTEXITCODE -eq 0) { Write-Host "CMake installed successfully." -ForegroundColor Green }
} catch {
    Write-Host "Failed to install CMake. You may need to install it manually from https://cmake.org/download/" -ForegroundColor Red
}
Write-Host ""

# 3. Install Visual Studio Community 2022 with C++ Workload
Write-Host "[3/3] Installing Visual Studio 2022 Community (C++ Desktop Development)..." -ForegroundColor Cyan
Write-Host "This is a large installation (several GBs) and may take a while." -ForegroundColor Yellow
try {
    # The --override argument passes parameters directly to the Visual Studio installer
    # --add Microsoft.VisualStudio.Workload.NativeDesktop: Adds C++ desktop dev workload
    # --includeRecommended: Adds recommended components
    # --passive: Shows progress but doesn't require interaction
    # --norestart: Don't restart automatically
    winget install -e --id Microsoft.VisualStudio.2022.Community --override "--add Microsoft.VisualStudio.Workload.NativeDesktop --includeRecommended --passive --norestart" --accept-source-agreements --accept-package-agreements
    
    if ($LASTEXITCODE -eq 0) { 
        Write-Host "Visual Studio installer started successfully." -ForegroundColor Green 
        Write-Host "Please wait for the Visual Studio Installer window to finish downloading and installing." -ForegroundColor Yellow
    }
} catch {
    Write-Host "Failed to start Visual Studio installation." -ForegroundColor Red
    Write-Host "Please install 'Visual Studio Community 2022' manually and select 'Desktop development with C++'." -ForegroundColor Red
}

Write-Host ""
Write-Host "==========================================" -ForegroundColor Cyan
Write-Host "Installation process initiated." -ForegroundColor Cyan
Write-Host "IMPORTANT: After all installations complete, please RESTART your computer/terminal to update system paths." -ForegroundColor Yellow
Write-Host "==========================================" -ForegroundColor Cyan
Write-Host "Press Enter to exit..."
Read-Host
