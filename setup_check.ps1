# PureVoice Environment Check Script

Write-Host "==========================================" -ForegroundColor Cyan
Write-Host "   PureVoice Environment Check" -ForegroundColor Cyan
Write-Host "==========================================" -ForegroundColor Cyan
Write-Host ""

$missingTools = @()

# 1. Check Go
try {
    $goVersion = go version
    Write-Host "[OK] Go is installed: $goVersion" -ForegroundColor Green
} catch {
    Write-Host "[MISSING] Go is not found." -ForegroundColor Red
    $missingTools += "Go (https://go.dev/dl/)"
}

# 2. Check CMake
try {
    $cmakeVersion = cmake --version | Select-Object -First 1
    if ($cmakeVersion) {
        Write-Host "[OK] CMake is installed: $cmakeVersion" -ForegroundColor Green
    } else {
        throw "CMake not found"
    }
} catch {
    Write-Host "[MISSING] CMake is not found." -ForegroundColor Red
    $missingTools += "CMake (https://cmake.org/download/)"
}

# 3. Check C++ Compiler (MSVC preferred)
try {
    # Check for cl.exe (MSVC)
    $clPath = Get-Command cl -ErrorAction SilentlyContinue
    if ($clPath) {
        Write-Host "[OK] MSVC Compiler (cl.exe) is found." -ForegroundColor Green
    } else {
        # Check for g++ as alternative
        $gppPath = Get-Command g++ -ErrorAction SilentlyContinue
        if ($gppPath) {
            Write-Host "[OK] GCC Compiler (g++) is found." -ForegroundColor Green
        } else {
            throw "No C++ compiler found"
        }
    }
} catch {
    Write-Host "[MISSING] C++ Compiler is not found." -ForegroundColor Red
    $missingTools += "Visual Studio 2022 with C++ Desktop Development (https://visualstudio.microsoft.com/vs/community/)"
}

Write-Host ""
if ($missingTools.Count -gt 0) {
    Write-Host "Please install the following tools to build and run the project:" -ForegroundColor Yellow
    foreach ($tool in $missingTools) {
        Write-Host " - $tool"
    }
    Write-Host ""
    Write-Host "After installing, please restart your terminal/IDE and run this script again." -ForegroundColor Gray
} else {
    Write-Host "All tools are ready! You can now build the project." -ForegroundColor Green
    Write-Host "1. Open Terminal"
    Write-Host "2. Run: cd client; mkdir build; cd build; cmake ..; cmake --build ."
    Write-Host "3. Run Server: cd server/signaling; go run main.go"
}

Write-Host ""
Write-Host "Press Enter to exit..."
Read-Host
