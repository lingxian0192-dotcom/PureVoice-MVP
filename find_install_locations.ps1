Write-Host "Searching Registry for Install Paths..."

# Check Go
Write-Host "`n--- Checking Go ---"
$goPath = $null
try {
    $goKey = Get-ItemProperty -Path "HKLM:\SOFTWARE\GoProgrammingLanguage" -ErrorAction SilentlyContinue
    if ($goKey) {
        $goPath = $goKey.installLocation
        Write-Host "Go Registry Path: $goPath"
    } else {
        # Try checking 64-bit registry specifically if running in 32-bit process
        $goKey = Get-ItemProperty -Path "Registry::HKEY_LOCAL_MACHINE\SOFTWARE\GoProgrammingLanguage" -ErrorAction SilentlyContinue
        if ($goKey) {
            $goPath = $goKey.installLocation
            Write-Host "Go Registry Path (Alt): $goPath"
        } else {
            Write-Host "Go not found in Registry"
        }
    }
} catch {
    Write-Host "Error checking Go registry: $_"
}

# Check CMake
Write-Host "`n--- Checking CMake ---"
try {
    # CMake keys usually look like HKLM\SOFTWARE\Kitware\CMake 3.28.1
    $cmakeKeys = Get-ChildItem -Path "HKLM:\SOFTWARE\Kitware" -ErrorAction SilentlyContinue
    if ($cmakeKeys) {
        foreach ($key in $cmakeKeys) {
            if ($key.Name -like "*CMake*") {
                $props = Get-ItemProperty -Path $key.PSPath
                Write-Host "CMake found at: $($props.InstallDir)"
            }
        }
    } else {
        Write-Host "CMake not found in Registry"
    }
} catch {
    Write-Host "Error checking CMake registry: $_"
}

# Check Visual Studio
Write-Host "`n--- Checking Visual Studio ---"
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if (Test-Path $vswhere) {
    Write-Host "vswhere found at $vswhere"
    $vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if ($vsPath) {
        Write-Host "Visual Studio Install Path: $vsPath"
    } else {
        Write-Host "Visual Studio found but C++ workload seems missing."
    }
} else {
    Write-Host "vswhere (VS Installer) not found"
}
