@echo off
setlocal

:: --- Configuration ---
set "PROJECT_ROOT=%~dp0"
set "LIBS_DIR=%PROJECT_ROOT%libs"

:: Paths to MinGW
set "MINGW_BIN=%LIBS_DIR%\mingw64\bin"

:: Paths to OpenCV
set "OPENCV_DIR=%LIBS_DIR%\OpenCV-MinGW-Build-OpenCV-3.4.1-x64"
set "OPENCV_INCLUDE=%OPENCV_DIR%\include"
set "OPENCV_LIB=%OPENCV_DIR%\x64\mingw\lib"
set "OPENCV_BIN=%OPENCV_DIR%\x64\mingw\bin"

:: --- Check Dependencies ---
if not exist "%MINGW_BIN%\gcc.exe" (
    echo [ERROR] MinGW not found at: %MINGW_BIN%
    echo Please follow manual_setup_c.md to install dependencies.
    pause
    exit /b 1
)

if not exist "%OPENCV_DIR%" (
    echo [ERROR] OpenCV not found at: %OPENCV_DIR%
    echo Please follow manual_setup_c.md to install dependencies.
    pause
    exit /b 1
)

:: --- Add to PATH ---
echo Adding MinGW and OpenCV to PATH...
set "PATH=%MINGW_BIN%;%OPENCV_BIN%;%PATH%"

:: --- Compile ---
echo Compiling sleep_detector.c...
gcc sleep_detector.c -o sleep_detector.exe ^
    -I"%OPENCV_INCLUDE%" ^
    -L"%OPENCV_LIB%" ^
    -lopencv_core341 ^
    -lopencv_highgui341 ^
    -lopencv_imgproc341 ^
    -lopencv_objdetect341 ^
    -lopencv_imgcodecs341 ^
    -lopencv_videoio341

if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Compilation failed.
    pause
    exit /b 1
)

:: --- Run ---
echo Compilation Successful! Running program...
sleep_detector.exe

endlocal
