# Wrapper script to launch the installer with Administrator privileges
$scriptPath = Join-Path $PSScriptRoot "install_tools.ps1"
Write-Host "Requesting Administrator privileges to run: $scriptPath"
Start-Process powershell -Verb RunAs -ArgumentList "-NoExit", "-ExecutionPolicy", "Bypass", "-File", """$scriptPath"""
