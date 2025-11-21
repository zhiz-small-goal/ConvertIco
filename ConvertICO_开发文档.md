# ConvertICO 项目开发文档

> **项目名称**: ConvertICO - 图像到ICO格式转换工具  
> **版本**: v1.0  
> **创建日期**: 2025-11-04  
> **开发语言**: C++  
> **依赖库**: stb_image.h, stb_image_write.h

---

## 📑 目录

1. [项目概述](#1-项目概述)
2. [需求分析](#2-需求分析)
3. [技术方案](#3-技术方案)
4. [详细设计](#4-详细设计)
5. [数据结构设计](#5-数据结构设计)
6. [核心算法](#6-核心算法)
7. [开发计划](#7-开发计划)
8. [测试计划](#8-测试计划)
9. [风险评估](#9-风险评估)
10. [附录](#10-附录)

---

## 1. 项目概述

### 1.1 项目背景
Windows ICO文件格式是Windows操作系统中广泛使用的图标格式，但主流的图像处理库（如stb_image_write）并不原生支持ICO格式的输出。本项目旨在实现一个轻量级、跨平台的ICO转换工具。

### 1.2 项目目标
- 将常见图像格式（PNG, JPG, BMP等）转换为ICO格式
- 生成包含多个尺寸的高质量ICO文件
- 支持透明通道（Alpha通道）
- 无需第三方商业库，仅使用stb系列开源库
- 跨平台兼容（Windows, Linux, macOS）

### 1.3 核心功能
1. **图像加载**: 支持PNG, JPG, BMP, TGA等格式
2. **多尺寸生成**: 自动生成16x16, 32x32, 48x48, 64x64, 128x128, 256x256等标准尺寸
3. **高质量缩放**: 使用双线性或双立方插值算法
4. **透明通道支持**: 保留并正确处理Alpha通道
5. **ICO文件生成**: 手动编码符合Windows标准的ICO文件

---

## 2. 需求分析

### 2.1 功能需求

#### FR-1: 图像加载
- **优先级**: 高
- **描述**: 能够加载常见的图像格式
- **支持格式**: PNG, JPG, BMP, TGA, GIF
- **要求**: 
  - 自动识别图像格式
  - 支持RGBA四通道
  - 正确处理透明通道

#### FR-2: 图像缩放
- **优先级**: 高
- **描述**: 将源图像缩放到多个标准尺寸
- **标准尺寸**: 16x16, 32x32, 48x48, 64x64, 128x128, 256x256
- **要求**:
  - 保持纵横比
  - 高质量缩放算法
  - 支持透明背景

#### FR-3: ICO文件生成
- **优先级**: 高
- **描述**: 生成符合Windows规范的ICO文件
- **要求**:
  - 包含多个尺寸的图像
  - 支持32位色彩（RGBA）
  - 正确的文件结构和字节序

#### FR-4: 命令行接口
- **优先级**: 中
- **描述**: 提供简洁的命令行操作
- **格式**: `convertico <input> <output>`
- **示例**: `convertico logo.png output.ico`

### 2.2 非功能需求

#### NFR-1: 性能要求
- 单个图像转换时间 < 1秒（256x256及以下）
- 内存占用合理（< 100MB）

#### NFR-2: 兼容性要求
- Windows 7及以上
- Linux (主流发行版)
- macOS 10.12及以上

#### NFR-3: 代码质量
- 代码结构清晰，模块化设计
- 充分的错误处理
- 详细的代码注释

---

## 3. 技术方案

### 3.1 技术选型

| 技术/库 | 用途 | 选择理由 |
|---------|------|----------|
| **stb_image.h** | 图像加载 | 单头文件、无依赖、支持多格式 |
| **stb_image_resize2.h** | 图像缩放 | STB系列库、高质量缩放算法 |
| **手动编码** | ICO格式输出 | stb_image_write不支持ICO |
| **C++ 标准库** | 文件操作、内存管理 | 跨平台、无额外依赖 |

### 3.2 架构设计

```
┌─────────────────────────────────────────────────┐
│                 Main Program                     │
│            (convertico.cpp)                      │
└────────┬────────────────────────────────────────┘
         │
         ▼
┌─────────────────────────────────────────────────┐
│              Image Loader Module                 │
│          (使用 stb_image.h)                      │
│  - 加载源图像                                     │
│  - 获取宽度、高度、通道数                          │
└────────┬────────────────────────────────────────┘
         │
         ▼
┌─────────────────────────────────────────────────┐
│            Image Resize Module                   │
│       (使用 stb_image_resize2.h)                 │
│  - 生成多个尺寸版本                               │
│  - 双立方插值缩放                                 │
│  - 保持Alpha通道                                 │
└────────┬────────────────────────────────────────┘
         │
         ▼
┌─────────────────────────────────────────────────┐
│          BMP Encoder Module                      │
│         (手动实现)                                │
│  - 转换RGBA为BGRA                                │
│  - 生成BITMAPINFOHEADER                          │
│  - 处理4字节对齐                                  │
│  - 上下翻转图像                                   │
└────────┬────────────────────────────────────────┘
         │
         ▼
┌─────────────────────────────────────────────────┐
│           ICO Writer Module                      │
│          (手动实现)                               │
│  - 构建ICONDIR结构                               │
│  - 构建ICONDIRENTRY数组                          │
│  - 计算偏移量                                     │
│  - 写入完整ICO文件                                │
└─────────────────────────────────────────────────┘
```

### 3.3 ICO文件格式详解

#### 3.3.1 文件结构

```
+-------------------+
|   ICONDIR         |  6 bytes (文件头)
+-------------------+
|   ICONDIRENTRY #1 |  16 bytes (第一个图像目录)
|   ICONDIRENTRY #2 |  16 bytes (第二个图像目录)
|   ...             |
|   ICONDIRENTRY #N |  16 bytes (第N个图像目录)
+-------------------+
|   Image Data #1   |  Variable size (第一个图像的BMP数据)
|   Image Data #2   |  Variable size (第二个图像的BMP数据)
|   ...             |
|   Image Data #N   |  Variable size (第N个图像的BMP数据)
+-------------------+
```

#### 3.3.2 ICONDIR 结构

```cpp
struct ICONDIR {
    uint16_t idReserved;  // 必须为 0
    uint16_t idType;      // 1 = ICO, 2 = CUR
    uint16_t idCount;     // 图像数量
};
```

#### 3.3.3 ICONDIRENTRY 结构

```cpp
struct ICONDIRENTRY {
    uint8_t  bWidth;          // 宽度 (0 表示 256)
    uint8_t  bHeight;         // 高度 (0 表示 256)
    uint8_t  bColorCount;     // 颜色数 (0 表示 >=256色)
    uint8_t  bReserved;       // 保留，必须为 0
    uint16_t wPlanes;         // 色彩平面数 (0 或 1)
    uint16_t wBitCount;       // 每像素位数 (32 for RGBA)
    uint32_t dwBytesInRes;    // 图像数据大小（字节）
    uint32_t dwImageOffset;   // 图像数据在文件中的偏移量
};
```

#### 3.3.4 BMP 图像数据结构

```cpp
struct BITMAPINFOHEADER {
    uint32_t biSize;          // 结构体大小 (40 bytes)
    int32_t  biWidth;         // 图像宽度
    int32_t  biHeight;        // 图像高度 * 2 (包括AND掩码)
    uint16_t biPlanes;        // 必须为 1
    uint16_t biBitCount;      // 每像素位数 (32)
    uint32_t biCompression;   // 压缩类型 (0 = BI_RGB)
    uint32_t biSizeImage;     // 图像数据大小
    int32_t  biXPelsPerMeter; // 水平分辨率 (0)
    int32_t  biYPelsPerMeter; // 垂直分辨率 (0)
    uint32_t biClrUsed;       // 使用的颜色数 (0)
    uint32_t biClrImportant;  // 重要颜色数 (0)
};
// 后面紧跟像素数据 (BGRA格式，从下往上)
```

---

## 4. 详细设计

### 4.1 模块划分

#### 模块1: 图像加载器 (ImageLoader)
```cpp
class ImageLoader {
public:
    // 加载图像文件
    static unsigned char* Load(const char* filename, 
                               int* width, 
                               int* height, 
                               int* channels);
    
    // 释放图像数据
    static void Free(unsigned char* data);
};
```

#### 模块2: 图像缩放器 (ImageResizer)
```cpp
class ImageResizer {
public:
    // 缩放图像到指定尺寸
    static unsigned char* Resize(const unsigned char* input,
                                 int input_w, int input_h,
                                 int output_w, int output_h,
                                 int channels);
};
```

#### 模块3: BMP编码器 (BMPEncoder)
```cpp
class BMPEncoder {
public:
    // 将RGBA数据编码为BMP格式（用于ICO）
    static std::vector<uint8_t> EncodeToBMP(const unsigned char* rgba_data,
                                            int width,
                                            int height);
private:
    // RGBA转BGRA
    static void ConvertRGBAToBGRA(const unsigned char* rgba,
                                  unsigned char* bgra,
                                  int width, int height);
    
    // 垂直翻转图像
    static void FlipVertical(unsigned char* data,
                            int width, int height,
                            int channels);
};
```

#### 模块4: ICO写入器 (ICOWriter)
```cpp
class ICOWriter {
public:
    // 写入ICO文件
    static bool Write(const char* filename,
                     const std::vector<IconImage>& images);
private:
    // 构建ICONDIR
    static void BuildIconDir(std::vector<uint8_t>& buffer,
                            int image_count);
    
    // 构建ICONDIRENTRY
    static void BuildIconDirEntry(std::vector<uint8_t>& buffer,
                                 const IconImage& image,
                                 uint32_t offset);
    
    // 计算偏移量
    static uint32_t CalculateOffset(const std::vector<IconImage>& images,
                                   int index);
};
```

#### 辅助结构
```cpp
struct IconImage {
    int width;
    int height;
    std::vector<uint8_t> bmp_data;  // BMP格式的图像数据
};
```

### 4.2 主流程设计

```cpp
int main(int argc, char* argv[]) {
    // 1. 参数解析
    // 2. 加载源图像
    // 3. 生成多个尺寸的图像
    // 4. 转换为BMP格式
    // 5. 写入ICO文件
    // 6. 清理资源
}
```

详细流程：

```
开始
  │
  ├─→ 检查命令行参数
  │     ├─ 参数不足？→ 显示用法 → 退出
  │     └─ 参数正确 → 继续
  │
  ├─→ 加载源图像 (stbi_load)
  │     ├─ 加载失败？→ 显示错误 → 退出
  │     └─ 加载成功 → 继续
  │
  ├─→ 确保图像为RGBA格式
  │     └─ 如果不是4通道，转换为4通道
  │
  ├─→ 生成多尺寸图像
  │     ├─ For 每个标准尺寸 (16, 32, 48, 64, 128, 256):
  │     │   ├─ 如果源图像 >= 该尺寸
  │     │   │   ├─ 缩放图像 (stbir_resize)
  │     │   │   ├─ 转换为BMP格式
  │     │   │   └─ 添加到图像列表
  │     │   └─ 否则跳过（不放大）
  │
  ├─→ 构建ICO文件
  │     ├─ 写入ICONDIR (6字节)
  │     ├─ 写入所有ICONDIRENTRY (16字节 × N)
  │     └─ 写入所有BMP图像数据
  │
  ├─→ 保存到文件
  │     ├─ 写入失败？→ 显示错误 → 退出
  │     └─ 写入成功 → 显示成功消息
  │
  └─→ 清理内存
        └─ 释放所有分配的图像数据
        
结束
```

---

## 5. 数据结构设计

### 5.1 核心数据结构

```cpp
// ICO文件头
#pragma pack(push, 1)
struct ICONDIR {
    uint16_t idReserved;  // 0
    uint16_t idType;      // 1
    uint16_t idCount;     // 图像数量
};
#pragma pack(pop)

// ICO图像目录项
#pragma pack(push, 1)
struct ICONDIRENTRY {
    uint8_t  bWidth;
    uint8_t  bHeight;
    uint8_t  bColorCount;
    uint8_t  bReserved;
    uint16_t wPlanes;
    uint16_t wBitCount;
    uint32_t dwBytesInRes;
    uint32_t dwImageOffset;
};
#pragma pack(pop)

// BMP信息头
#pragma pack(push, 1)
struct BITMAPINFOHEADER {
    uint32_t biSize;
    int32_t  biWidth;
    int32_t  biHeight;
    uint16_t biPlanes;
    uint16_t biBitCount;
    uint32_t biCompression;
    uint32_t biSizeImage;
    int32_t  biXPelsPerMeter;
    int32_t  biYPelsPerMeter;
    uint32_t biClrUsed;
    uint32_t biClrImportant;
};
#pragma pack(pop)

// 图像容器
struct IconImage {
    int width;
    int height;
    std::vector<uint8_t> bmp_data;
    
    size_t GetSize() const {
        return bmp_data.size();
    }
};
```

### 5.2 标准尺寸定义

```cpp
const int STANDARD_SIZES[] = {16, 32, 48, 64, 128, 256};
const int NUM_STANDARD_SIZES = sizeof(STANDARD_SIZES) / sizeof(STANDARD_SIZES[0]);
```

---

## 6. 核心算法

### 6.1 图像缩放算法

**算法选择**: 双立方插值 (Bicubic Interpolation)

**优点**:
- 比双线性插值质量更高
- 边缘更平滑
- STB库原生支持

**实现**:
```cpp
unsigned char* ResizeImage(const unsigned char* input,
                          int input_w, int input_h,
                          int output_w, int output_h,
                          int channels) {
    unsigned char* output = new unsigned char[output_w * output_h * channels];
    
    stbir_resize_uint8_linear(
        input, input_w, input_h, 0,
        output, output_w, output_h, 0,
        (stbir_pixel_layout)channels
    );
    
    return output;
}
```

### 6.2 RGBA到BGRA转换

**说明**: BMP格式使用BGRA颜色顺序，需要转换

```cpp
void ConvertRGBAToBGRA(const unsigned char* rgba,
                       unsigned char* bgra,
                       int width, int height) {
    for (int i = 0; i < width * height; i++) {
        bgra[i*4 + 0] = rgba[i*4 + 2];  // B
        bgra[i*4 + 1] = rgba[i*4 + 1];  // G
        bgra[i*4 + 2] = rgba[i*4 + 0];  // R
        bgra[i*4 + 3] = rgba[i*4 + 3];  // A
    }
}
```

### 6.3 图像垂直翻转

**说明**: BMP格式从下往上存储，需要翻转

```cpp
void FlipVertical(unsigned char* data, int width, int height, int channels) {
    int row_size = width * channels;
    unsigned char* temp = new unsigned char[row_size];
    
    for (int y = 0; y < height / 2; y++) {
        unsigned char* row1 = data + y * row_size;
        unsigned char* row2 = data + (height - 1 - y) * row_size;
        
        memcpy(temp, row1, row_size);
        memcpy(row1, row2, row_size);
        memcpy(row2, temp, row_size);
    }
    
    delete[] temp;
}
```

### 6.4 偏移量计算

```cpp
uint32_t CalculateImageOffset(const std::vector<IconImage>& images, int index) {
    // 基础偏移 = ICONDIR + 所有ICONDIRENTRY
    uint32_t offset = sizeof(ICONDIR) + images.size() * sizeof(ICONDIRENTRY);
    
    // 加上前面所有图像的大小
    for (int i = 0; i < index; i++) {
        offset += images[i].GetSize();
    }
    
    return offset;
}
```

---

## 7. 开发计划

### 7.1 阶段划分

#### 📌 第一阶段：基础框架搭建 (预计2小时)
- [x] 项目结构设计
- [ ] 创建基本文件结构
- [ ] 定义数据结构
- [ ] 实现命令行参数解析
- [ ] 添加stb_image_resize2.h（如果需要）

**产出**: 可编译的框架代码

#### 📌 第二阶段：图像加载与缩放 (预计2小时)
- [ ] 实现ImageLoader模块
- [ ] 实现ImageResizer模块
- [ ] 测试图像加载功能
- [ ] 测试图像缩放功能
- [ ] 处理边界情况（小图、大图）

**产出**: 能够加载和缩放图像

#### 📌 第三阶段：BMP编码器 (预计3小时)
- [ ] 实现RGBA到BGRA转换
- [ ] 实现图像垂直翻转
- [ ] 实现BITMAPINFOHEADER构建
- [ ] 实现完整BMP数据生成
- [ ] 测试BMP编码正确性

**产出**: 能够生成BMP格式数据

#### 📌 第四阶段：ICO写入器 (预计3小时)
- [ ] 实现ICONDIR构建
- [ ] 实现ICONDIRENTRY构建
- [ ] 实现偏移量计算
- [ ] 实现完整ICO文件写入
- [ ] 测试ICO文件正确性

**产出**: 能够生成ICO文件

#### 📌 第五阶段：测试与优化 (预计2小时)
- [ ] 单元测试
- [ ] 集成测试
- [ ] 性能测试
- [ ] 内存泄漏检测
- [ ] 错误处理完善
- [ ] 代码优化

**产出**: 稳定的1.0版本

#### 📌 第六阶段：文档与发布 (预计1小时)
- [ ] 编写README.md
- [ ] 编写使用说明
- [ ] 代码注释完善
- [ ] 编译不同平台版本

**产出**: 可发布的完整项目

### 7.2 里程碑

| 里程碑 | 完成标志 | 预计时间 |
|--------|---------|---------|
| M1: 框架完成 | 代码可编译运行 | 2小时 |
| M2: 图像处理完成 | 能加载和缩放图像 | 4小时 |
| M3: 编码器完成 | 能生成BMP数据 | 7小时 |
| M4: 核心功能完成 | 能生成ICO文件 | 10小时 |
| M5: 测试完成 | 所有测试通过 | 12小时 |
| M6: 项目发布 | 文档完善，可发布 | 13小时 |

### 7.3 开发顺序

```
Day 1:
  上午:
    - 搭建基础框架
    - 实现数据结构
    - 命令行参数解析
  
  下午:
    - 实现图像加载
    - 实现图像缩放
    - 基本测试

Day 2:
  上午:
    - 实现BMP编码器
    - RGBA到BGRA转换
    - 图像翻转功能
  
  下午:
    - 实现ICO写入器
    - ICONDIR构建
    - ICONDIRENTRY构建

Day 3:
  上午:
    - 完整集成测试
    - Bug修复
  
  下午:
    - 优化和文档
    - 最终发布
```

---

## 8. 测试计划

### 8.1 测试用例设计

#### TC-1: 基本功能测试
| 测试项 | 输入 | 预期输出 | 优先级 |
|--------|------|---------|--------|
| 加载PNG | 512x512 PNG | 成功加载 | 高 |
| 加载JPG | 1024x1024 JPG | 成功加载 | 高 |
| 加载BMP | 256x256 BMP | 成功加载 | 中 |
| 生成ICO | 任意图像 | 包含6个尺寸的ICO | 高 |

#### TC-2: 边界条件测试
| 测试项 | 输入 | 预期输出 | 优先级 |
|--------|------|---------|--------|
| 小图像 | 8x8 PNG | 只包含合适尺寸 | 高 |
| 大图像 | 4096x4096 PNG | 包含所有标准尺寸 | 中 |
| 非正方形 | 800x600 PNG | 正确裁剪/缩放 | 高 |
| 单通道 | 灰度图 | 转换为RGBA | 中 |

#### TC-3: 透明度测试
| 测试项 | 输入 | 预期输出 | 优先级 |
|--------|------|---------|--------|
| 全透明 | 透明PNG | 保留透明度 | 高 |
| 半透明 | 半透明PNG | 保留半透明 | 高 |
| 不透明 | JPG (无Alpha) | 添加完全不透明Alpha | 中 |

#### TC-4: 错误处理测试
| 测试项 | 输入 | 预期输出 | 优先级 |
|--------|------|---------|--------|
| 文件不存在 | 不存在的文件 | 错误提示 | 高 |
| 无效格式 | .txt文件 | 错误提示 | 高 |
| 内存不足 | 超大图像 | 优雅处理 | 低 |
| 无写入权限 | 只读目录 | 错误提示 | 中 |

### 8.2 测试方法

#### 单元测试
```cpp
// 测试RGBA到BGRA转换
void TestRGBAToBGRA() {
    unsigned char rgba[8] = {255, 0, 0, 255,  // 红色
                             0, 255, 0, 255}; // 绿色
    unsigned char bgra[8];
    
    ConvertRGBAToBGRA(rgba, bgra, 2, 1);
    
    assert(bgra[0] == 0);    // B
    assert(bgra[1] == 0);    // G
    assert(bgra[2] == 255);  // R
    assert(bgra[3] == 255);  // A
}
```

#### 集成测试
```bash
# 测试PNG转ICO
./convertico test_images/logo_512.png output.ico
# 验证ICO文件
file output.ico  # 应显示 "MS Windows icon resource"
```

#### 手动测试
1. 在Windows资源管理器中查看ICO文件
2. 在Photoshop/GIMP中打开ICO文件
3. 右键查看ICO属性，确认包含多个尺寸

### 8.3 测试数据准备

```
test_images/
├── logo_512.png          # 标准PNG，512x512
├── photo_2048.jpg        # 大尺寸JPG，2048x2048
├── icon_16.png           # 小尺寸PNG，16x16
├── transparent.png       # 带透明通道
├── rectangle_800x600.png # 非正方形
├── grayscale.png         # 灰度图
└── invalid.txt           # 无效文件
```

---

## 9. 风险评估

### 9.1 技术风险

| 风险 | 影响 | 概率 | 缓解措施 |
|------|------|------|---------|
| STB库版本兼容性问题 | 中 | 低 | 使用最新稳定版，充分测试 |
| 字节序问题（大小端） | 高 | 中 | 使用#pragma pack，显式处理 |
| 内存泄漏 | 中 | 中 | 使用智能指针，Valgrind检测 |
| 浮点精度问题 | 低 | 低 | 使用整数运算，避免浮点 |

### 9.2 性能风险

| 风险 | 影响 | 概率 | 缓解措施 |
|------|------|------|---------|
| 大图像处理慢 | 中 | 高 | 只缩小不放大，优化算法 |
| 内存占用过高 | 中 | 中 | 及时释放内存，避免重复分配 |
| 文件IO瓶颈 | 低 | 低 | 使用缓冲写入 |

### 9.3 兼容性风险

| 风险 | 影响 | 概率 | 缓解措施 |
|------|------|------|---------|
| Windows版本差异 | 低 | 低 | 遵循标准ICO格式规范 |
| Linux/macOS图标显示 | 低 | 中 | 主要针对Windows，其他系统次要 |
| 第三方软件识别问题 | 中 | 低 | 严格按照微软ICO规范实现 |

---

## 10. 附录

### 10.1 参考资料

1. **ICO格式规范**
   - Microsoft ICO Format Specification
   - https://en.wikipedia.org/wiki/ICO_(file_format)

2. **STB库文档**
   - stb_image.h: https://github.com/nothings/stb/blob/master/stb_image.h
   - stb_image_resize2.h: https://github.com/nothings/stb/blob/master/stb_image_resize2.h

3. **BMP格式文档**
   - BITMAPINFOHEADER Structure
   - https://docs.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-bitmapinfoheader

### 10.2 字节序说明

Windows使用**小端序** (Little-Endian):
- 多字节数据的低位字节存储在低地址

示例：
```
uint32_t value = 0x12345678

内存布局 (小端序):
地址: [0x00] [0x01] [0x02] [0x03]
数据:  0x78   0x56   0x34   0x12
```

### 10.3 调试技巧

#### 使用十六进制编辑器查看ICO文件
```
偏移   00 01 02 03 04 05 06 07 08 09 0A 0B 0C 0D 0E 0F
0000   00 00 01 00 06 00 10 10 00 00 01 00 20 00 68 04  ........ .....h.
       ^^^^^ ^^^^^ ^^^^^
       保留  类型  数量
```

#### 常见问题调试
1. **ICO文件无法打开**
   - 检查文件头是否正确 (00 00 01 00)
   - 检查偏移量计算是否正确

2. **图标显示异常**
   - 检查BGRA颜色顺序
   - 检查图像是否垂直翻转
   - 检查Alpha通道是否正确

3. **文件大小异常**
   - 检查dwBytesInRes是否正确
   - 检查是否有额外数据

### 10.4 编译说明

#### Windows (MSVC)
```bash
cl /EHsc /O2 convertico.cpp /Fe:convertico.exe
```

#### Windows (MinGW)
```bash
g++ -o convertico.exe convertico.cpp -O2 -std=c++11
```

#### Linux / macOS
```bash
g++ -o convertico convertico.cpp -O2 -std=c++11
```

### 10.5 版本历史规划

- **v1.0** (当前开发版)
  - 基本PNG/JPG/BMP转ICO功能
  - 标准尺寸支持
  - 透明通道支持

- **v1.1** (未来计划)
  - 自定义尺寸支持
  - 批量转换功能
  - 进度显示

- **v2.0** (远期规划)
  - GUI界面
  - 拖放支持
  - 实时预览

---

## 📝 开发检查清单

### 代码质量
- [ ] 所有函数都有注释
- [ ] 错误处理完善
- [ ] 没有内存泄漏
- [ ] 没有魔法数字（使用常量）
- [ ] 代码格式统一

### 功能完整性
- [ ] 支持PNG格式
- [ ] 支持JPG格式
- [ ] 支持BMP格式
- [ ] 生成多尺寸ICO
- [ ] 保留透明通道
- [ ] 命令行参数正确

### 测试覆盖
- [ ] 基本功能测试通过
- [ ] 边界条件测试通过
- [ ] 透明度测试通过
- [ ] 错误处理测试通过

### 文档完整
- [ ] README.md编写
- [ ] 代码注释完整
- [ ] 使用示例清晰

---

**文档版本**: v1.0  
**最后更新**: 2025-11-04  
**维护者**: 开发团队

---

## 附：快速开始指南

当你准备开始开发时，按照以下步骤：

1. **阅读本文档** - 理解整体设计
2. **准备测试图像** - 创建test_images目录
3. **实现框架** - 从数据结构开始
4. **逐模块开发** - 按照开发计划顺序
5. **持续测试** - 每完成一个模块就测试
6. **集成优化** - 所有模块完成后整体优化

**预计总开发时间**: 13小时  
**最小可用版本**: 10小时

Good luck! 🚀


