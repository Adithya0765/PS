@echo off
REM ============================================================
REM  BURN RATE - one-click Windows build
REM
REM  Needs ONE of:
REM    * Visual Studio 2019/2022 with "Desktop development with C++"
REM    * MinGW-w64 g++ on PATH
REM  Easiest path: open the folder in Visual Studio and press F5.
REM ============================================================
setlocal

where cmake >nul 2>nul
if errorlevel 1 (
    echo [x] CMake was not found on PATH.
    echo     Install it from https://cmake.org/download/ or open CMakeLists.txt in Visual Studio.
    pause
    exit /b 1
)

if exist build rmdir /s /q build
mkdir build
pushd build

REM Prefer Visual Studio generator, fall back to MinGW, then plain Makefiles.
cmake .. -G "Visual Studio 17 2022" -A x64 >nul 2>nul
if errorlevel 1 cmake .. -G "Visual Studio 16 2019" -A x64 >nul 2>nul
if errorlevel 1 cmake .. -G "MinGW Makefiles" >nul 2>nul
if errorlevel 1 cmake .. >nul 2>nul

cmake --build . --config Release
if errorlevel 1 (
    echo.
    echo [x] Build failed. See the messages above.
    popd
    pause
    exit /b 1
)

popd
echo.
echo ============================================================
echo   Built: build\Release\BurnRate.exe  (or build\BurnRate.exe)
echo ============================================================
if exist build\Release\BurnRate.exe (
    copy /y build\Release\BurnRate.exe BurnRate.exe >nul
    echo   Copied to: BurnRate.exe
)
pause
endlocal
