@echo off
setlocal

echo ===================================================
echo Building DeepScanRecover using Visual Studio 2019
echo ===================================================

set BUILD_DIR=build-vs2019

echo.
echo [1/3] Configuring CMake project...
"C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" -G "Visual Studio 16 2019" -A x64 -S . -B %BUILD_DIR%
if %ERRORLEVEL% neq 0 (
    echo [ERROR] CMake configuration failed!
    exit /b %ERRORLEVEL%
)

echo.
echo [2/3] Building Debug configuration...
"C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" --build %BUILD_DIR% --config Debug
if %ERRORLEVEL% neq 0 (
    echo [ERROR] Debug build failed!
    exit /b %ERRORLEVEL%
)

echo.
echo [3/3] Building Release configuration...
"C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" --build %BUILD_DIR% --config Release
if %ERRORLEVEL% neq 0 (
    echo [ERROR] Release build failed!
    exit /b %ERRORLEVEL%
)

echo.
echo ===================================================
echo Build completed successfully!
echo Executables are located in:
echo   %BUILD_DIR%\Debug\
echo   %BUILD_DIR%\Release\
echo ===================================================

endlocal
