/*
 * ConvertICO - 图像到ICO格式转换工具
 * 版本: v1.0
 * 日期: 2025-11-04
 * 
 * 功能：将PNG/JPG/BMP等格式转换为Windows ICO图标文件
 * 使用：convertico <input_image> <output.ico>
 * 
 * 编译标准: C++11
 * 特性使用: 智能指针、auto、range-based for、nullptr
 * 
 * ============================================================================
 * 编译时配置选项 - 控制默认生成的ICO尺寸
 * ============================================================================
 * 
 * 方式1：生成所有标准尺寸（默认）
 *   g++ -std=c++11 -O2 convertico.cpp -o convertico.exe
 * 
 * 方式2：只生成单个尺寸（如256x256）
 *   g++ -std=c++11 -O2 -DDEFAULT_SIZE=256 convertico.cpp -o convertico_256.exe
 * 
 * 方式3：生成指定的多个尺寸（如16,32,48）
 *   g++ -std=c++11 -O2 -DDEFAULT_SIZES=16,32,48 convertico.cpp -o convertico_small.exe
 * 
 * 支持的尺寸：16, 32, 48, 64, 128, 256
 */

#include <iostream>
#include <vector>
#include <cstring>
#include <cstdint>
#include <fstream>
#include <memory>      // C++11: std::unique_ptr, std::shared_ptr
#include <algorithm>   // std::min, std::max

// STB Image 库 - 用于加载图像
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

// STB Image Resize 库 - 用于高质量图像缩放
#define STB_IMAGE_RESIZE_IMPLEMENTATION
#include "stb_image_resize2.h"

// ============================================================================
// 数据结构定义 - 使用 #pragma pack 确保字节对齐
// ============================================================================

// ICO文件头 (6字节)
#pragma pack(push, 1)
struct ICONDIR {
    uint16_t idReserved;  // 必须为 0
    uint16_t idType;      // 1 = ICO图标, 2 = CUR光标
    uint16_t idCount;     // 图像数量
};
#pragma pack(pop)

// ICO图像目录项 (16字节)
#pragma pack(push, 1)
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
#pragma pack(pop)

// BMP信息头 (40字节) - 用于ICO中的每个图像
#pragma pack(push, 1)
struct BITMAPINFOHEADER {
    uint32_t biSize;          // 结构体大小 (40)
    int32_t  biWidth;         // 图像宽度
    int32_t  biHeight;        // 图像高度 * 2 (包括AND掩码)
    uint16_t biPlanes;        // 必须为 1
    uint16_t biBitCount;      // 每像素位数 (32)
    uint32_t biCompression;   // 压缩类型 (0 = BI_RGB 无压缩)
    uint32_t biSizeImage;     // 图像数据大小
    int32_t  biXPelsPerMeter; // 水平分辨率 (通常为 0)
    int32_t  biYPelsPerMeter; // 垂直分辨率 (通常为 0)
    uint32_t biClrUsed;       // 使用的颜色数 (0 = 全部)
    uint32_t biClrImportant;  // 重要颜色数 (0 = 全部)
};
#pragma pack(pop)

// ============================================================================
// C++11 智能指针类型定义和自定义删除器
// ============================================================================

// STB Image 加载的图像需要用 stbi_image_free 释放
struct StbiDeleter {
    void operator()(unsigned char* ptr) const {
        if (ptr) {
            stbi_image_free(ptr);
        }
    }
};

// 使用 unique_ptr 管理 stbi_load 返回的图像数据
using StbiImagePtr = std::unique_ptr<unsigned char, StbiDeleter>;

// 使用 unique_ptr 管理 new[] 分配的数组
using ImageDataPtr = std::unique_ptr<unsigned char[]>;

// ============================================================================
// 常量定义 - 编译时配置
// ============================================================================

// ============================================================================
// 编译时尺寸配置
// ============================================================================
// 优先级：DEFAULT_SIZES > DEFAULT_SIZE > 默认所有尺寸
// 
// 示例：
//   未定义任何宏 → 使用所有标准尺寸
//   -DDEFAULT_SIZE=256 → 只生成 256x256
//   -DDEFAULT_SIZES=16,32,48 → 生成 16, 32, 48 三个尺寸

#if defined(DEFAULT_SIZES)
    // 方式1: 指定多个尺寸（编译时宏展开）
    // 示例: -DDEFAULT_SIZES=16,32,48
    #define STRINGIFY(x) #x
    #define TOSTRING(x) STRINGIFY(x)
    const int TARGET_SIZES[] = {DEFAULT_SIZES};
    const int NUM_TARGET_SIZES = sizeof(TARGET_SIZES) / sizeof(TARGET_SIZES[0]);
    const char* SIZE_CONFIG = "自定义多尺寸: " TOSTRING(DEFAULT_SIZES);

#elif defined(DEFAULT_SIZE)
    // 方式2: 指定单个尺寸
    // 示例: -DDEFAULT_SIZE=256
    const int TARGET_SIZES[] = {DEFAULT_SIZE};
    const int NUM_TARGET_SIZES = 1;
    #define STRINGIFY(x) #x
    #define TOSTRING(x) STRINGIFY(x)
    const char* SIZE_CONFIG = "单尺寸模式: " TOSTRING(DEFAULT_SIZE) "x" TOSTRING(DEFAULT_SIZE);

#else
    // 方式3: 默认 - 所有标准尺寸
    const int TARGET_SIZES[] = {16, 32, 48, 64, 128, 256};
    const int NUM_TARGET_SIZES = sizeof(TARGET_SIZES) / sizeof(TARGET_SIZES[0]);
    const char* SIZE_CONFIG = "标准全尺寸模式 (16, 32, 48, 64, 128, 256)";

#endif

// 有效的ICO尺寸范围
const int MIN_ICO_SIZE = 16;
const int MAX_ICO_SIZE = 256;

// ============================================================================
// 图像数据容器
// ============================================================================

/**
 * IconImage - 存储单个尺寸的图标数据
 */
struct IconImage {
    int width;                      // 图像宽度
    int height;                     // 图像高度
    std::vector<uint8_t> bmp_data;  // BMP格式的图像数据
    
    // 获取BMP数据大小
    size_t GetSize() const {
        return bmp_data.size();
    }
};

// ============================================================================
// 工具函数声明 - 使用 C++11 智能指针
// ============================================================================

// 显示使用说明
void ShowUsage(const char* program_name);

// 从文件路径中提取目录路径
std::string GetDirectory(const std::string& filepath);

// 从文件路径中提取文件名（不含扩展名）
std::string GetFilenameWithoutExtension(const std::string& filepath);

// 生成输出ICO文件名（同目录，同名，.ico扩展名）
std::string GenerateOutputFilename(const std::string& input_filepath);

// 加载图像文件 - 返回智能指针管理的图像数据
StbiImagePtr LoadImage(const char* filename, int* width, int* height, int* channels);

// 确保图像为RGBA格式（4通道）- 使用智能指针管理内存
ImageDataPtr EnsureRGBA(const unsigned char* data, int width, int height, int channels);

// 缩放图像到指定尺寸 - 返回智能指针管理的图像数据
ImageDataPtr ResizeImage(const unsigned char* input, int input_w, int input_h, 
                         int output_w, int output_h);

// 将RGBA转换为BGRA（BMP使用BGRA顺序）- 原地修改
void ConvertRGBAToBGRA(unsigned char* data, int width, int height);

// 垂直翻转图像（BMP是从下往上存储的）- 原地修改
void FlipVertical(unsigned char* data, int width, int height);

// 将RGBA图像编码为BMP格式（用于ICO）
std::vector<uint8_t> EncodeToBMP(const unsigned char* rgba_data, int width, int height);

// 写入ICO文件
bool WriteICOFile(const char* filename, const std::vector<IconImage>& images);

// ============================================================================
// 主函数
// ============================================================================

int main(int argc, char* argv[]) {
    // ========================================
    // 修复 Windows 控制台中文乱码
    // ========================================
#ifdef _WIN32
    // 设置控制台代码页为 UTF-8
    system("chcp 65001 >nul 2>nul");
#endif
    
    // ========================================
    // 1. 参数解析 - 支持拖放和命令行两种方式
    // ========================================
    std::string input_filename;
    std::string output_filename;
    
    if (argc == 2) {
        // 方式1: 拖放模式 - 只有输入文件，自动生成输出文件名
        // 例如：将 logo.png 拖到 convertico.exe 上
        // 输出：logo.ico（同目录）
        input_filename = argv[1];
        output_filename = GenerateOutputFilename(input_filename);
        
        std::cout << "ConvertICO v1.0 - 图像转ICO工具 (拖放模式)\n";
        std::cout << "================================\n";
        std::cout << "编译配置: " << SIZE_CONFIG << "\n";
        std::cout << "输入文件: " << input_filename << "\n";
        std::cout << "输出文件: " << output_filename << " (自动生成)\n\n";
        
    } else if (argc == 3) {
        // 方式2: 命令行模式 - 指定输入和输出文件
        // 例如：convertico.exe input.png output.ico
        input_filename = argv[1];
        output_filename = argv[2];
        
        std::cout << "ConvertICO v1.0 - 图像转ICO工具\n";
        std::cout << "================================\n";
        std::cout << "编译配置: " << SIZE_CONFIG << "\n";
        std::cout << "输入文件: " << input_filename << "\n";
        std::cout << "输出文件: " << output_filename << "\n\n";
        
    } else {
        // 参数错误 - 显示使用说明
        ShowUsage(argv[0]);
        std::cout << "\n按任意键退出...";
        std::cin.get();
        return 1;
    }
    
    // ========================================
    // 2. 加载源图像 - 使用智能指针自动管理内存
    // ========================================
    std::cout << "[1/5] 加载源图像...\n";
    
    int width, height, channels;
    auto source_image = LoadImage(input_filename.c_str(), &width, &height, &channels);
    
    if (!source_image) {
        std::cerr << "错误: 无法加载图像 \"" << input_filename << "\"\n";
        std::cerr << "支持的格式: PNG, JPG, BMP, TGA, GIF\n";
        std::cout << "\n按任意键退出...";
        std::cin.get();
        return 1;
    }
    
    std::cout << "  尺寸: " << width << "x" << height << "\n";
    std::cout << "  通道数: " << channels << "\n";
    
    // ========================================
    // 3. 确保图像为RGBA格式 - 智能指针自动管理转换后的数据
    // ========================================
    auto rgba_image = EnsureRGBA(source_image.get(), width, height, channels);
    // source_image 会在作用域结束时自动释放
    
    std::cout << "  已转换为RGBA格式\n\n";
    
    // ========================================
    // 4. 生成多尺寸图像 - 使用编译时配置的尺寸
    // ========================================
    std::cout << "[2/5] 生成多尺寸图像...\n";
    
    std::vector<IconImage> icon_images;
    
    // 取源图像和目标图像的较小值（避免过度放大）
    const int source_size = std::min(width, height);
    
    for (int i = 0; i < NUM_TARGET_SIZES; i++) {
        const int target_size = TARGET_SIZES[i];
        int actual_size = target_size;
        
        // 智能处理：如果目标尺寸大于源图像
        if (target_size > source_size) {
            // 使用源图像尺寸，避免放大导致质量下降
            actual_size = source_size;
            std::cout << "  ⚠ 警告: 目标 " << target_size << "x" << target_size 
                      << " 超过源图像，降级为 " << actual_size << "x" << actual_size << "\n";
        } else {
            std::cout << "  生成 " << target_size << "x" << target_size << "...\n";
        }
        
        // 缩放图像 - 智能指针自动管理内存
        auto resized = ResizeImage(rgba_image.get(), width, height, 
                                   actual_size, actual_size);
        
        if (!resized) {
            std::cerr << "  警告: 缩放失败，跳过此尺寸\n";
            continue;
        }
        
        // 编码为BMP格式
        auto bmp_data = EncodeToBMP(resized.get(), actual_size, actual_size);
        // resized 在作用域结束时自动释放
        
        // 添加到图像列表
        IconImage img;
        img.width = actual_size;
        img.height = actual_size;
        img.bmp_data = std::move(bmp_data);  // C++11: 移动语义，避免拷贝
        icon_images.push_back(img);
        
        // 如果已经降级到源尺寸，后续更大的尺寸都会是同样结果，跳过
        if (actual_size == source_size && i < NUM_TARGET_SIZES - 1) {
            std::cout << "  ℹ 提示: 后续更大尺寸已跳过（都将是 " << source_size 
                      << "x" << source_size << "）\n";
            break;  // 提前退出循环
        }
    }
    
    // rgba_image 智能指针会在作用域结束时自动释放
    
    if (icon_images.empty()) {
        std::cerr << "错误: 没有生成任何图像\n";
        std::cout << "\n按任意键退出...";
        std::cin.get();
        return 1;
    }
    
    std::cout << "  成功生成 " << icon_images.size() << " 个尺寸\n\n";
    
    // ========================================
    // 5. 写入ICO文件
    // ========================================
    std::cout << "[3/5] 写入ICO文件...\n";
    
    if (!WriteICOFile(output_filename.c_str(), icon_images)) {
        std::cerr << "错误: 无法写入ICO文件 \"" << output_filename << "\"\n";
        std::cout << "\n按任意键退出...";
        std::cin.get();
        return 1;
    }
    
    std::cout << "  文件已保存\n\n";
    
    // ========================================
    // 6. 完成
    // ========================================
    std::cout << "✓ 转换成功完成!\n";
    std::cout << "  输出: " << output_filename << "\n";
    std::cout << "  包含尺寸: ";
    for (size_t i = 0; i < icon_images.size(); i++) {
        std::cout << icon_images[i].width << "x" << icon_images[i].height;
        if (i < icon_images.size() - 1) std::cout << ", ";
    }
    std::cout << "\n";
    
    return 0;
}

// ============================================================================
// 工具函数实现
// ============================================================================

/**
 * 显示使用说明
 */
void ShowUsage(const char* program_name) {
    std::cout << "ConvertICO v1.0 - 图像转ICO工具\n";
    std::cout << "================================\n\n";
    std::cout << "用法1: 拖放模式 (推荐)\n";
    std::cout << "  将图片文件直接拖到 " << program_name << " 上\n";
    std::cout << "  自动生成同名的 .ico 文件\n\n";
    std::cout << "  示例:\n";
    std::cout << "    拖放 logo.png    → 生成 logo.ico\n";
    std::cout << "    拖放 photo.jpg   → 生成 photo.ico\n";
    std::cout << "    拖放 icon.bmp    → 生成 icon.ico\n\n";
    std::cout << "用法2: 命令行模式\n";
    std::cout << "  " << program_name << " <输入图像> <输出.ico>\n\n";
    std::cout << "  示例:\n";
    std::cout << "    " << program_name << " logo.png output.ico\n";
    std::cout << "    " << program_name << " photo.jpg D:\\icons\\app.ico\n\n";
    std::cout << "支持的输入格式:\n";
    std::cout << "  PNG, JPG, BMP, TGA, GIF\n\n";
    std::cout << "说明:\n";
    std::cout << "  - 自动生成多个标准尺寸 (16, 32, 48, 64, 128, 256)\n";
    std::cout << "  - 保留透明通道 (Alpha)\n";
    std::cout << "  - 推荐输入正方形图像\n";
}

/**
 * 从文件路径中提取目录路径
 * @param filepath 完整文件路径
 * @return 目录路径（包含末尾分隔符）
 * 
 * 示例:
 *   "D:\\images\\photo.png" → "D:\\images\\"
 *   "logo.png" → ""（当前目录）
 *   "/home/user/pic.jpg" → "/home/user/"
 * 
 * C++11 最佳实践: 使用 std::string，正确处理跨平台路径
 */
std::string GetDirectory(const std::string& filepath) {
    // 查找最后一个路径分隔符（支持 Windows \ 和 Unix /）
    size_t last_sep = filepath.find_last_of("\\/");
    
    if (last_sep == std::string::npos) {
        // 没有找到分隔符，说明是当前目录的文件
        return "";
    }
    
    // 返回包含分隔符的目录路径
    return filepath.substr(0, last_sep + 1);
}

/**
 * 从文件路径中提取文件名（不含扩展名）
 * @param filepath 完整文件路径
 * @return 文件名（不含扩展名和路径）
 * 
 * 示例:
 *   "D:\\images\\photo.png" → "photo"
 *   "logo.jpg" → "logo"
 *   "my.photo.png" → "my.photo"（保留中间的点）
 *   "/home/user/icon.ico" → "icon"
 * 
 * C++11 最佳实践: 正确处理边界情况
 */
std::string GetFilenameWithoutExtension(const std::string& filepath) {
    // 1. 先提取文件名部分（去掉目录）
    size_t last_sep = filepath.find_last_of("\\/");
    std::string filename = (last_sep == std::string::npos) 
                           ? filepath 
                           : filepath.substr(last_sep + 1);
    
    // 2. 去掉扩展名（最后一个点之后的部分）
    size_t last_dot = filename.find_last_of('.');
    
    if (last_dot == std::string::npos || last_dot == 0) {
        // 没有扩展名，或者文件名以点开头（如 .gitignore）
        return filename;
    }
    
    // 返回不含扩展名的文件名
    return filename.substr(0, last_dot);
}

/**
 * 生成输出ICO文件名（同目录，同名，.ico扩展名）
 * @param input_filepath 输入文件路径
 * @return 输出ICO文件路径
 * 
 * 示例:
 *   "D:\\images\\photo.png" → "D:\\images\\photo.ico"
 *   "logo.jpg" → "logo.ico"
 *   "C:\\temp\\my.icon.bmp" → "C:\\temp\\my.icon.ico"
 * 
 * C++11 最佳实践: 组合使用其他函数，确保路径正确
 */
std::string GenerateOutputFilename(const std::string& input_filepath) {
    std::string directory = GetDirectory(input_filepath);
    std::string basename = GetFilenameWithoutExtension(input_filepath);
    
    // 组合: 目录 + 文件名 + .ico
    return directory + basename + ".ico";
}

/**
 * 加载图像文件
 * @return 智能指针管理的图像数据，失败返回 nullptr
 * 
 * C++11 最佳实践: 使用 unique_ptr 自动管理 stbi_load 返回的内存
 */
StbiImagePtr LoadImage(const char* filename, int* width, int* height, int* channels) {
    // stbi_load 会自动识别图像格式
    // 返回的数据格式为: RGBA, RGB, GA, 或 G (取决于原图)
    unsigned char* raw_ptr = stbi_load(filename, width, height, channels, 0);
    
    // 使用自定义 deleter 的 unique_ptr 管理内存
    // 当智能指针销毁时，会自动调用 stbi_image_free
    return StbiImagePtr(raw_ptr, StbiDeleter());
}

/**
 * 确保图像为RGBA格式（4通道）
 * @param data 源图像数据（不会被修改）
 * @return 智能指针管理的RGBA图像数据
 * 
 * C++11 最佳实践: 
 * - 总是返回新分配的RGBA数据，由调用者管理
 * - 使用 unique_ptr<unsigned char[]> 自动管理数组内存
 */
ImageDataPtr EnsureRGBA(const unsigned char* data, int width, int height, int channels) {
    const int pixel_count = width * height;
    
    // 分配RGBA缓冲区，使用智能指针管理
    ImageDataPtr rgba(new unsigned char[pixel_count * 4]);
    
    for (int i = 0; i < pixel_count; i++) {
        if (channels == 4) {
            // 已经是RGBA，直接复制
            rgba[i*4 + 0] = data[i*4 + 0];  // R
            rgba[i*4 + 1] = data[i*4 + 1];  // G
            rgba[i*4 + 2] = data[i*4 + 2];  // B
            rgba[i*4 + 3] = data[i*4 + 3];  // A
        } else if (channels == 3) {
            // RGB -> RGBA (添加不透明Alpha)
            rgba[i*4 + 0] = data[i*3 + 0];  // R
            rgba[i*4 + 1] = data[i*3 + 1];  // G
            rgba[i*4 + 2] = data[i*3 + 2];  // B
            rgba[i*4 + 3] = 255;            // A (不透明)
        } else if (channels == 2) {
            // GA -> RGBA
            rgba[i*4 + 0] = data[i*2 + 0];  // R = G
            rgba[i*4 + 1] = data[i*2 + 0];  // G = G
            rgba[i*4 + 2] = data[i*2 + 0];  // B = G
            rgba[i*4 + 3] = data[i*2 + 1];  // A
        } else if (channels == 1) {
            // G -> RGBA
            rgba[i*4 + 0] = data[i];        // R = G
            rgba[i*4 + 1] = data[i];        // G = G
            rgba[i*4 + 2] = data[i];        // B = G
            rgba[i*4 + 3] = 255;            // A (不透明)
        }
    }
    
    return rgba;  // C++11: 返回值优化 (RVO)，无需显式 std::move
}

/**
 * 缩放图像到指定尺寸
 * 使用STB Image Resize的高质量缩放算法
 * @return 智能指针管理的缩放后图像数据，失败返回 nullptr
 * 
 * C++11 最佳实践: 使用 unique_ptr 管理动态分配的数组
 */
ImageDataPtr ResizeImage(const unsigned char* input, int input_w, int input_h, 
                         int output_w, int output_h) {
    // 分配输出缓冲区，使用智能指针管理
    ImageDataPtr output(new unsigned char[output_w * output_h * 4]);
    
    // 使用STBIR_RGBA格式和默认的高质量过滤器
    // stbir_resize_uint8_linear 返回 output_pixels（成功）或 NULL（失败）
    unsigned char* result = stbir_resize_uint8_linear(
        input, input_w, input_h, 0,           // 源图像
        output.get(), output_w, output_h, 0,  // 目标图像
        STBIR_RGBA                             // 4通道RGBA (非预乘Alpha)
    );
    
    if (!result) {
        return nullptr;  // 失败时返回空指针，output 会自动释放
    }
    
    return output;  // C++11: 移动语义，转移所有权
}

/**
 * 将RGBA转换为BGRA（BMP使用BGRA颜色顺序）
 */
void ConvertRGBAToBGRA(unsigned char* data, int width, int height) {
    int pixel_count = width * height;
    
    for (int i = 0; i < pixel_count; i++) {
        // 交换R和B通道
        unsigned char temp = data[i*4 + 0];  // 保存R
        data[i*4 + 0] = data[i*4 + 2];       // B -> R位置
        data[i*4 + 2] = temp;                // R -> B位置
        // G和A保持不变
    }
}

/**
 * 垂直翻转图像（BMP是从下往上存储的）
 * 
 * C++11 最佳实践: 使用 unique_ptr 管理临时缓冲区，确保异常安全
 */
void FlipVertical(unsigned char* data, int width, int height) {
    const int row_size = width * 4;  // RGBA = 4字节/像素
    
    // 使用智能指针管理临时缓冲区
    ImageDataPtr temp(new unsigned char[row_size]);
    
    // 交换上下行
    for (int y = 0; y < height / 2; y++) {
        unsigned char* row1 = data + y * row_size;
        unsigned char* row2 = data + (height - 1 - y) * row_size;
        
        memcpy(temp.get(), row1, row_size);
        memcpy(row1, row2, row_size);
        memcpy(row2, temp.get(), row_size);
    }
    
    // temp 智能指针在作用域结束时自动释放
}

/**
 * 将RGBA图像编码为BMP格式（用于ICO）
 * 
 * BMP格式说明:
 * - ICO中的BMP不包含BITMAPFILEHEADER，只有BITMAPINFOHEADER + 像素数据
 * - 颜色顺序为BGRA（不是RGBA）
 * - 像素从下往上存储（需要垂直翻转）
 * - 每行需要4字节对齐（32位RGBA天然对齐）
 * 
 * C++11 最佳实践: 使用智能指针管理临时缓冲区
 */
std::vector<uint8_t> EncodeToBMP(const unsigned char* rgba_data, int width, int height) {
    const int pixel_count = width * height;
    
    // 复制数据以便修改，使用智能指针管理
    ImageDataPtr bmp_pixels(new unsigned char[pixel_count * 4]);
    memcpy(bmp_pixels.get(), rgba_data, pixel_count * 4);
    
    // 转换RGBA为BGRA
    ConvertRGBAToBGRA(bmp_pixels.get(), width, height);
    
    // 垂直翻转
    FlipVertical(bmp_pixels.get(), width, height);
    
    // 构建BITMAPINFOHEADER
    BITMAPINFOHEADER header;
    header.biSize = sizeof(BITMAPINFOHEADER);
    header.biWidth = width;
    header.biHeight = height * 2;  // 高度*2（包括AND掩码，虽然我们使用Alpha通道）
    header.biPlanes = 1;
    header.biBitCount = 32;        // 32位RGBA
    header.biCompression = 0;      // BI_RGB (无压缩)
    header.biSizeImage = pixel_count * 4;
    header.biXPelsPerMeter = 0;
    header.biYPelsPerMeter = 0;
    header.biClrUsed = 0;
    header.biClrImportant = 0;
    
    // 组合: BITMAPINFOHEADER + 像素数据
    std::vector<uint8_t> bmp_data;
    bmp_data.reserve(sizeof(BITMAPINFOHEADER) + pixel_count * 4);
    
    // 写入头部
    const uint8_t* header_bytes = reinterpret_cast<const uint8_t*>(&header);
    bmp_data.insert(bmp_data.end(), header_bytes, header_bytes + sizeof(BITMAPINFOHEADER));
    
    // 写入像素数据
    bmp_data.insert(bmp_data.end(), bmp_pixels.get(), bmp_pixels.get() + pixel_count * 4);
    
    // bmp_pixels 智能指针在作用域结束时自动释放
    
    return bmp_data;  // C++11: 移动语义自动优化
}

/**
 * 写入ICO文件
 * 
 * ICO文件结构:
 * 1. ICONDIR (6字节)
 * 2. ICONDIRENTRY数组 (16字节 × N)
 * 3. 图像数据 (BMP格式)
 */
bool WriteICOFile(const char* filename, const std::vector<IconImage>& images) {
    if (images.empty()) {
        return false;
    }
    
    // 打开文件
    std::ofstream file(filename, std::ios::binary);
    if (!file) {
        return false;
    }
    
    // ========================================
    // 1. 写入ICONDIR
    // ========================================
    ICONDIR dir;
    dir.idReserved = 0;
    dir.idType = 1;  // 1 = ICO
    dir.idCount = static_cast<uint16_t>(images.size());
    
    file.write(reinterpret_cast<const char*>(&dir), sizeof(ICONDIR));
    
    // ========================================
    // 2. 计算偏移量并写入ICONDIRENTRY数组
    // ========================================
    // 第一个图像的偏移 = ICONDIR + 所有ICONDIRENTRY
    uint32_t offset = sizeof(ICONDIR) + images.size() * sizeof(ICONDIRENTRY);
    
    for (size_t i = 0; i < images.size(); i++) {
        const IconImage& img = images[i];
        
        ICONDIRENTRY entry;
        entry.bWidth = (img.width == 256) ? 0 : static_cast<uint8_t>(img.width);
        entry.bHeight = (img.height == 256) ? 0 : static_cast<uint8_t>(img.height);
        entry.bColorCount = 0;      // 0 表示 >= 256色
        entry.bReserved = 0;
        entry.wPlanes = 1;
        entry.wBitCount = 32;       // 32位RGBA
        entry.dwBytesInRes = static_cast<uint32_t>(img.GetSize());
        entry.dwImageOffset = offset;
        
        file.write(reinterpret_cast<const char*>(&entry), sizeof(ICONDIRENTRY));
        
        // 更新偏移量
        offset += img.GetSize();
    }
    
    // ========================================
    // 3. 写入所有图像数据
    // ========================================
    for (const IconImage& img : images) {
        file.write(reinterpret_cast<const char*>(img.bmp_data.data()), img.GetSize());
    }
    
    file.close();
    return true;
}

