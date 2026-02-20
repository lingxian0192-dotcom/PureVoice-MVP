@echo off
setlocal

:: 1. Find vcvars64.bat
set "VS_PATH=F:\Visual Studio"
set "VCVARS=%VS_PATH%\VC\Auxiliary\Build\vcvars64.bat"

if not exist "%VCVARS%" (
    echo [ERROR] vcvars64.bat not found at: %VCVARS%
    echo Trying VsDevCmd.bat...
    set "VCVARS=%VS_PATH%\Common7\Tools\VsDevCmd.bat"
)

if not exist "%VCVARS%" (
    echo [ERROR] Could not find Visual Studio environment script.
    echo Please check your installation path.
    exit /b 1
)

echo [INFO] Found VS Environment: %VCVARS%
call "%VCVARS%"

:: 2. Configure CMake
echo [INFO] Configuring CMake...
set "CMAKE_EXE=%VS_PATH%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"

if not exist "%CMAKE_EXE%" (
    echo [ERROR] CMake not found at: %CMAKE_EXE%
    exit /b 1
)

cd /d "%~dp0\client"
if not exist "build" mkdir build
cd build

:: Clean cache if needed
if exist "CMakeCache.txt" del "CMakeCache.txt"

"%CMAKE_EXE%" .. -DCMAKE_POLICY_VERSION_MINIMUM=3.5
if %errorlevel% neq 0 (
    echo [ERROR] CMake configuration failed.
    exit /b %errorlevel%
)

:: 3. Build
echo [INFO] Building Client...
"%CMAKE_EXE%" --build . --config Release
if %errorlevel% neq 0 (
    echo [ERROR] Build failed.
    exit /b %errorlevel%
)

echo [SUCCESS] Build complete!
echo.
echo [INFO] Launching Client...
if exist "bin\Release\PureVoiceClient.exe" (
    start "" "bin\Release\PureVoiceClient.exe" "purevoice://room/1001"
) else (
    echo [ERROR] Could not find executable at bin\Release\PureVoiceClient.exe
    echo Trying Release\PureVoiceClient.exe...
    start "" "Release\PureVoiceClient.exe" "purevoice://room/1001"
)

endlocal
