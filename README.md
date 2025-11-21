# ConvertICO - 图像转ICO格式转换工具

[![C++11](https://img.shields.io/badge/C%2B%2B-11-blue.svg)](https://en.cppreference.com/w/cpp/11)
[![License](https://img.shields.io/badge/license-MIT-green.svg)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-Windows%20%7C%20Linux%20%7C%20macOS-lightgrey.svg)](https://github.com)

一个轻量级、跨平台的图像到ICO格式转换工具，使用 C++11 和 STB 库实现。

## ✨ 特性

- ✅ **多格式支持**: PNG, JPG, BMP, TGA, GIF
- ✅ **多尺寸生成**: 自动生成 16x16, 32x32, 48x48, 64x64, 128x128, 256x256 六种标准尺寸
- ✅ **透明通道**: 完美保留 Alpha 透明通道
- ✅ **高质量缩放**: 使用双线性插值算法
- ✅ **零依赖**: 仅使用 STB 单头文件库，无需额外依赖
- ✅ **内存安全**: C++11 智能指针，零内存泄漏
- ✅ **跨平台**: Windows, Linux, macOS

## 📦 快速开始

### Windows 用户

1. **下载或编译**
   ```bash
   # 如果已有 convertico.exe，跳过此步骤
   compile.bat
   ```

2. **使用方法**
   ```bash
   # 基本用法
   convertico.exe input.png output.ico
   
   # 示例
   convertico.exe logo.png app_icon.ico
   ```

3. **测试**
   ```bash
   # 将测试图片重命名为 test.png，然后运行
   test.bat
   ```

### Linux / macOS 用户

1. **编译**
   ```bash
   g++ -std=c++11 -O2 convertico.cpp -o convertico
   ```

2. **使用方法**
   ```bash
   ./convertico input.png output.ico
   ```

## 🎯 使用示例

### 示例 1：PNG 转 ICO

```bash
convertico.exe photo.png icon.ico
```

**输出：**
```
ConvertICO v1.0 - 图像转ICO工具
================================
输入文件: photo.png
输出文件: icon.ico

[1/5] 加载源图像...
  尺寸: 512x512
  通道数: 4
  已转换为RGBA格式

[2/5] 生成多尺寸图像...
  生成 16x16...
  生成 32x32...
  生成 48x48...
  生成 64x64...
  生成 128x128...
  生成 256x256...
  成功生成 6 个尺寸

[3/5] 写入ICO文件...
  文件已保存

✓ 转换成功完成!
  输出: icon.ico
  包含尺寸: 16x16, 32x32, 48x48, 64x64, 128x128, 256x256
```

### 示例 2：JPG 转 ICO

```bash
convertico.exe background.jpg app_icon.ico
```

### 示例 3：批处理转换

**Windows (batch):**
```bat
@echo off
for %%f in (*.png) do (
    convertico.exe "%%f" "%%~nf.ico"
)
```

**Linux/macOS (bash):**
```bash
for file in *.png; do
    ./convertico "$file" "${file%.png}.ico"
done
```

## 📋 系统要求

### 编译要求

- **编译器**: 
  - GCC 4.8+ (支持 C++11)
  - Clang 3.3+ (支持 C++11)
  - MSVC 2015+ (支持 C++11)
- **标准**: C++11 或更高

### 运行要求

- Windows 7 及以上
- Linux (任何现代发行版)
- macOS 10.9 及以上

## 🔧 编译说明

### Windows (MinGW)

```bash
g++ -std=c++11 -Wall -Wextra -O2 convertico.cpp -o convertico.exe
```

或直接运行：
```bash
compile.bat
```

### Linux

```bash
g++ -std=c++11 -Wall -Wextra -O2 convertico.cpp -o convertico
```

### macOS

```bash
clang++ -std=c++11 -Wall -Wextra -O2 convertico.cpp -o convertico
```

## 📚 技术细节

### ICO 文件格式

本工具生成的 ICO 文件符合 Windows 图标标准：

```
ICO 文件结构:
┌─────────────────────────────┐
│  ICONDIR (6字节)            │  ← 文件头
├─────────────────────────────┤
│  ICONDIRENTRY #1 (16字节)   │  ← 16x16 图像目录
│  ICONDIRENTRY #2 (16字节)   │  ← 32x32 图像目录
│  ICONDIRENTRY #3 (16字节)   │  ← 48x48 图像目录
│  ICONDIRENTRY #4 (16字节)   │  ← 64x64 图像目录
│  ICONDIRENTRY #5 (16字节)   │  ← 128x128 图像目录
│  ICONDIRENTRY #6 (16字节)   │  ← 256x256 图像目录
├─────────────────────────────┤
│  BMP Data #1                │  ← 16x16 图像数据
│  BMP Data #2                │  ← 32x32 图像数据
│  BMP Data #3                │  ← 48x48 图像数据
│  BMP Data #4                │  ← 64x64 图像数据
│  BMP Data #5                │  ← 128x128 图像数据
│  BMP Data #6                │  ← 256x256 图像数据
└─────────────────────────────┘
```

### C++11 特性使用

- **智能指针**: `std::unique_ptr` 自动管理内存，零泄漏
- **自定义删除器**: 正确释放 STB 库分配的内存
- **移动语义**: 避免不必要的拷贝
- **auto 关键字**: 类型推导，代码更简洁
- **nullptr**: 类型安全的空指针
- **Range-based for**: 简洁的容器遍历

详见：[C++11改进总结.md](C++11改进总结.md)

### 使用的库

- **[stb_image.h](https://github.com/nothings/stb)**: 图像加载 (v2.30)
- **[stb_image_resize2.h](https://github.com/nothings/stb)**: 图像缩放 (v2.17)

## ❓ 常见问题

### 1. 为什么生成的 ICO 文件只包含部分尺寸？

**原因**: 程序不会放大图像，只会缩小。如果源图像太小，大尺寸会被跳过。

**解决**: 使用至少 256x256 的源图像。

### 2. 为什么透明背景变成了白色/黑色？

**原因**: 源图像可能不包含 Alpha 通道（如 JPG 格式）。

**解决**: 使用 PNG 格式，并确保图像包含透明通道。

### 3. 双击 exe 文件一闪而过？

**原因**: 程序需要命令行参数。

**解决**: 
- 在命令提示符中运行
- 或拖放图像文件到 exe 上
- 或使用 `test.bat` 脚本

### 4. 编译时出现 "stb_image_resize2.h not found"？

**解决**: 下载缺失的库文件：
```bash
# Windows PowerShell
Invoke-WebRequest -Uri "https://raw.githubusercontent.com/nothings/stb/master/stb_image_resize2.h" -OutFile "stb_image_resize2.h"

# Linux/macOS
wget https://raw.githubusercontent.com/nothings/stb/master/stb_image_resize2.h
```

## 📝 开发文档

详细的开发文档和设计说明：

- [ConvertICO_开发文档.md](ConvertICO_开发文档.md) - 完整的设计文档
- [C++11改进总结.md](C++11改进总结.md) - C++11 最佳实践

## 🤝 贡献

欢迎提交 Issue 和 Pull Request！

## 📄 许可证

本项目基于 MIT 许可证开源。

## 🙏 致谢

- [STB库](https://github.com/nothings/stb) by Sean Barrett
- Windows ICO 格式规范

## 📮 联系方式

如有问题或建议，请提交 Issue。

---

**ConvertICO** - 简单、高效、可靠的 ICO 转换工具


