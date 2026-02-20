$paths = @(
    "C:\Program Files\Go\bin\go.exe",
    "C:\Go\bin\go.exe",
    "C:\Program Files\CMake\bin\cmake.exe",
    "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat",
    "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\devenv.exe"
)

foreach ($p in $paths) {
    if (Test-Path $p) {
        Write-Host "Found: $p"
    } else {
        Write-Host "Not Found: $p"
    }
}

Write-Host "`nCurrent PATH Environment Variable:"
$env:Path -split ';'
