@echo off
chcp 65001 >nul
echo ========================================
echo Tank Battle World - Compile Script
echo ========================================
echo.

where gcc >nul 2>&1
if %errorlevel% equ 0 (
    echo GCC compiler detected
    echo Compiling...
    gcc test.c -o tank_battle.exe -lgdi32 -luser32
    if %errorlevel% equ 0 (
        echo Compilation successful!
        echo Starting game...
        start tank_battle.exe
    ) else (
        echo Compilation failed!
    )
) else (
    where cl >nul 2>&1
    if %errorlevel% equ 0 (
        echo MSVC compiler detected
        echo Compiling...
        cl test.c /Fe:tank_battle.exe /link user32.lib gdi32.lib
        if %errorlevel% equ 0 (
            echo Compilation successful!
            echo Starting game...
            start tank_battle.exe
        ) else (
            echo Compilation failed!
        )
    ) else (
        echo Error: No C compiler found!
        echo.
        echo Please install one of the following compilers:
        echo 1. MinGW-w64 (GCC)
        echo 2. Visual Studio (MSVC)
        echo.
        echo Install MinGW-w64:
        echo   - Visit https://www.mingw-w64.org/
        echo   - Or use scoop install mingw
        echo   - Or use choco install mingw
    )
)

pause