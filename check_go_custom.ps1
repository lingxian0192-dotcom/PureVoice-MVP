$goPaths = @(
    "F:\Go\bin\go.exe",
    "F:\Program Files\Go\bin\go.exe",
    "C:\Go\bin\go.exe",
    "$env:USERPROFILE\go\bin\go.exe",
    "$env:USERPROFILE\sdk\go*\bin\go.exe" # Common for go version manager
)

$found = $false
foreach ($p in $goPaths) {
    if (Test-Path $p) {
        Write-Host "Found Go at: $p"
        $found = $true
        break
    }
}

if (-not $found) {
    Write-Host "Go Not Found in common locations."
}
