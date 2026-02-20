# Final Runner Script
Write-Host "Starting PureVoice System..." -ForegroundColor Cyan

# 1. Start Signaling Server (Python)
# First, kill any process using port 8080 to avoid conflicts
Write-Host "Checking for existing server on port 8080..." -ForegroundColor Yellow
$portProcess = Get-NetTCPConnection -LocalPort 8080 -ErrorAction SilentlyContinue
if ($portProcess) {
    Write-Host "Killing old server process (PID: $($portProcess.OwningProcess))..." -ForegroundColor Yellow
    Stop-Process -Id $portProcess.OwningProcess -Force -ErrorAction SilentlyContinue
}

$serverPath = Join-Path $PSScriptRoot "server\signaling_py\main.py"
if (Test-Path $serverPath) {
    Write-Host "Starting Signaling Server..." -ForegroundColor Yellow
    Start-Process powershell -ArgumentList "-NoExit", "-Command", "python '$serverPath'"
} else {
    Write-Host "[ERROR] Server script not found at: $serverPath" -ForegroundColor Red
}

# 2. Build and Run Client (in new CMD window so you can see build logs)
Write-Host "Starting Client Build & Run..." -ForegroundColor Yellow
Start-Process cmd -ArgumentList "/k build_and_run_client.bat"

Write-Host ""
Write-Host "Two new windows should have opened." -ForegroundColor Green
Write-Host "1. A PowerShell window running the Python server."
Write-Host "2. A CMD window building the C++ client."
Write-Host "If the build succeeds, the client GUI will launch automatically."
