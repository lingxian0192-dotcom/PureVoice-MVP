if (Test-Path "F:\Visual Studio\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe") {
    Write-Host "Found VS CMake"
} else {
    Write-Host "VS CMake Not Found"
}
