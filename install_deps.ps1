$ErrorActionPreference = "Stop"
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12


$libsDir = "$PSScriptRoot\libs"
if (!(Test-Path -Path $libsDir)) {
    New-Item -ItemType Directory -Path $libsDir | Out-Null
}

# --- 1. MinGW-w64 ---
$mingwUrl = "https://github.com/brechtsanders/winlibs_mingw/releases/download/13.1.0-11.0.0-ucrt-r5/winlibs-x86_64-posix-seh-gcc-13.1.0-mingw-w64-11.0.0-ucrt-r5.zip"
$mingwZip = "$libsDir\mingw.zip"
$mingwDir = "$libsDir\mingw64"

if (!(Test-Path -Path $mingwDir)) {
    Write-Host "Downloading MinGW-w64..."
    Invoke-WebRequest -Uri $mingwUrl -OutFile $mingwZip
    
    Write-Host "Extracting MinGW-w64..."
    Expand-Archive -Path $mingwZip -DestinationPath $libsDir -Force
    
    # WinLibs extracts to a 'mingw64' folder usually.
    if (Test-Path -Path "$libsDir\mingw64") {
        Write-Host "MinGW installed."
    }
    else {
        Write-Error "MinGW extraction failed or unexpected structure."
    }
}
else {
    Write-Host "MinGW already installed."
}

# --- 2. OpenCV 3.4.1 (Huihut) ---
$opencvUrl = "https://github.com/huihut/OpenCV-MinGW-Build/releases/download/OpenCV-3.4.1/OpenCV-MinGW-Build-OpenCV-3.4.1-x64.zip"
$opencvZip = "$libsDir\opencv.zip"
$opencvDir = "$libsDir\OpenCV-MinGW-Build-OpenCV-3.4.1-x64"

if (!(Test-Path -Path $opencvDir)) {
    Write-Host "Downloading OpenCV 3.4.1..."
    Invoke-WebRequest -Uri $opencvUrl -OutFile $opencvZip
    
    Write-Host "Extracting OpenCV..."
    Expand-Archive -Path $opencvZip -DestinationPath $libsDir -Force
    
    if (Test-Path -Path $opencvDir) {
        Write-Host "OpenCV installed."
    }
    else {
        # Check if it extracted to a different name?
        $extractedItems = Get-ChildItem -Path $libsDir -Directory | Where-Object { $_.Name -like "OpenCV*" }
        if ($extractedItems) {
            Write-Host "OpenCV extracted to $($extractedItems[0].FullName)"
        }
        else {
            Write-Error "OpenCV extraction failed."
        }
    }
}
else {
    Write-Host "OpenCV already installed."
}

Write-Host "Dependencies installed in $libsDir"
