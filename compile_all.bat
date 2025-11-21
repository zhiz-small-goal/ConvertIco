@echo off
chcp 65001 >nul
cls
echo ========================================
echo ConvertICO 全套编译脚本
echo ========================================
echo.
echo 正在编译多个版本的 convertico.exe...
echo.

REM 1. 默认版本（所有尺寸）
echo [1/6] 编译默认版本（全尺寸）...
g++ -std=c++11 -Wall -Wextra -O2 convertico.cpp -o convertico.exe
if %ERRORLEVEL% NEQ 0 goto :error
echo       ✓ convertico.exe 编译成功

REM 2. 256x256 专用版本
echo [2/6] 编译 256x256 专用版本...
g++ -std=c++11 -Wall -Wextra -O2 -DDEFAULT_SIZE=256 convertico.cpp -o convertico_256.exe
if %ERRORLEVEL% NEQ 0 goto :error
echo       ✓ convertico_256.exe 编译成功

REM 3. 128x128 专用版本
echo [3/6] 编译 128x128 专用版本...
g++ -std=c++11 -Wall -Wextra -O2 -DDEFAULT_SIZE=128 convertico.cpp -o convertico_128.exe
if %ERRORLEVEL% NEQ 0 goto :error
echo       ✓ convertico_128.exe 编译成功

REM 4. 64x64 专用版本
echo [4/6] 编译 64x64 专用版本...
g++ -std=c++11 -Wall -Wextra -O2 -DDEFAULT_SIZE=64 convertico.cpp -o convertico_64.exe
if %ERRORLEVEL% NEQ 0 goto :error
echo       ✓ convertico_64.exe 编译成功

REM 5. 32x32 专用版本
echo [5/6] 编译 32x32 专用版本...
g++ -std=c++11 -Wall -Wextra -O2 -DDEFAULT_SIZE=32 convertico.cpp -o convertico_32.exe
if %ERRORLEVEL% NEQ 0 goto :error
echo       ✓ convertico_32.exe 编译成功

REM 6. 小尺寸版本（16, 32, 48）
echo [6/6] 编译小尺寸组合版本（16,32,48）...
g++ -std=c++11 -Wall -Wextra -O2 -DDEFAULT_SIZES=16,32,48 convertico.cpp -o convertico_small.exe
if %ERRORLEVEL% NEQ 0 goto :error
echo       ✓ convertico_small.exe 编译成功

echo.
echo ========================================
echo ✓ 全部编译成功！
echo ========================================
echo.
echo 生成的可执行文件：
echo.
echo   convertico.exe        - 全尺寸版本（16,32,48,64,128,256）
echo   convertico_256.exe    - 256x256 专用版
echo   convertico_128.exe    - 128x128 专用版
echo   convertico_64.exe     - 64x64 专用版
echo   convertico_32.exe     - 32x32 专用版
echo   convertico_small.exe  - 小尺寸版本（16,32,48）
echo.
echo ========================================
echo 使用方法：
echo   将图片拖到对应的 exe 上即可生成相应尺寸的 ico
echo.
echo 示例：
echo   拖到 convertico_256.exe  → 生成 256x256 的 ico
echo   拖到 convertico_64.exe   → 生成 64x64 的 ico
echo   拖到 convertico.exe      → 生成全尺寸 ico
echo ========================================
echo.
pause
exit /b 0

:error
echo.
echo ========================================
echo ✗ 编译失败！错误代码: %ERRORLEVEL%
echo ========================================
echo.
pause
exit /b 1

