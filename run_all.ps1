# PureVoice Launcher
# This script launches both the Signaling Server and the Client.

Write-Host "==========================================" -ForegroundColor Cyan
Write-Host "   PureVoice Launcher" -ForegroundColor Cyan
Write-Host "==========================================" -ForegroundColor Cyan

# 1. Start Signaling Server (Python) in a new window
Write-Host "[1/2] Starting Signaling Server..." -ForegroundColor Yellow
$serverPath = Join-Path $PSScriptRoot "server\signaling_py\main.py"

if (-not (Test-Path $serverPath)) {
    Write-Host "[ERROR] Signaling Server script not found at: $serverPath" -ForegroundColor Red
    exit 1
}

Start-Process powershell -ArgumentList "-NoExit", "-Command", "python '$serverPath'"
Write-Host "Server started in a new window." -ForegroundColor Green

# 2. Build and Run Client (C++)
Write-Host "[2/2] Building and Running Client..." -ForegroundColor Yellow
cmd /c build_and_run_client.bat

Write-Host ""
Write-Host "If the client launched successfully, you should see the GUI window." -ForegroundColor Cyan
Write-Host "Press Enter to exit this launcher..."
Read-Host
