# PureVoice Installer Downloader
# 此脚本将帮助您下载所需的安装包到当前目录

$webClient = New-Object System.Net.WebClient

Write-Host "正在下载安装包，请稍候..." -ForegroundColor Cyan

# 1. 下载 Go
Write-Host "1. 下载 Go (go1.21.6.windows-amd64.msi)..." -ForegroundColor Yellow
try {
    $webClient.DownloadFile("https://go.dev/dl/go1.21.6.windows-amd64.msi", "$PSScriptRoot\go_installer.msi")
    Write-Host "   [成功] 已保存为 go_installer.msi" -ForegroundColor Green
} catch {
    Write-Host "   [失败] 无法下载 Go，请手动访问 https://go.dev/dl/" -ForegroundColor Red
}

# 2. 下载 CMake
Write-Host "2. 下载 CMake (cmake-3.28.1-windows-x86_64.msi)..." -ForegroundColor Yellow
try {
    $webClient.DownloadFile("https://github.com/Kitware/CMake/releases/download/v3.28.1/cmake-3.28.1-windows-x86_64.msi", "$PSScriptRoot\cmake_installer.msi")
    Write-Host "   [成功] 已保存为 cmake_installer.msi" -ForegroundColor Green
} catch {
    Write-Host "   [失败] 无法下载 CMake，请手动访问 https://cmake.org/download/" -ForegroundColor Red
}

# 3. 下载 Visual Studio Installer
Write-Host "3. 下载 Visual Studio Installer (vs_community.exe)..." -ForegroundColor Yellow
try {
    $webClient.DownloadFile("https://c.s-microsoft.com/bundles/vs/2022/community/vs_community.exe", "$PSScriptRoot\vs_installer.exe")
    Write-Host "   [成功] 已保存为 vs_installer.exe" -ForegroundColor Green
} catch {
    Write-Host "   [失败] 无法下载 VS Installer，请手动访问 https://visualstudio.microsoft.com/vs/community/" -ForegroundColor Red
}

Write-Host ""
Write-Host "下载完成！" -ForegroundColor Cyan
Write-Host "请在左侧文件列表中找到并双击安装以下文件：" -ForegroundColor White
Write-Host "1. go_installer.msi (一路下一步)"
Write-Host "2. cmake_installer.msi (安装时选择 'Add CMake to system PATH')"
Write-Host "3. vs_installer.exe (安装时勾选 '使用 C++ 的桌面开发')"
Write-Host ""
Write-Host "安装完成后，请再次重启电脑。" -ForegroundColor Yellow
