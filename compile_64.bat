@echo off
chcp 65001 >nul
cls
echo ========================================
echo 编译 64x64 专用版本
echo ========================================
echo.

g++ -std=c++11 -Wall -Wextra -O2 -DDEFAULT_SIZE=64 convertico.cpp -o convertico_64.exe

if %ERRORLEVEL% EQU 0 (
    echo.
    echo ========================================
    echo ✓ 编译成功！
    echo ========================================
    echo.
    echo 生成文件: convertico_64.exe
    echo 功能: 只生成 64x64 尺寸的 ICO 文件
    echo.
    echo 使用方法:
    echo   将任意图片拖到 convertico_64.exe 上
    echo   自动生成同名的 .ico 文件（64x64）
    echo.
) else (
    echo.
    echo ========================================
    echo ✗ 编译失败！错误代码: %ERRORLEVEL%
    echo ========================================
)

echo.
pause

