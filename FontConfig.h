// FontConfig.h
#ifndef FONT_CONFIG_H
#define FONT_CONFIG_H

#include <Arduino.h>
#include <stdint.h>

// 字体类型枚举（放在这里定义，其他文件包含这个文件）
typedef enum {
    FONT_11x12 = 0,    // 11x12点阵
    FONT_15x16,        // 15x16点阵（我们目前使用的）
    FONT_24x24,        // 24x24点阵
    FONT_32x32,        // 32x32点阵
    
    FONT_ASCII_5x7,    // ASCII 5x7点阵
    FONT_ASCII_8x16,   // ASCII 8x16点阵
    FONT_ASCII_12x24,  // ASCII 12x24点阵
    FONT_ASCII_16x32,  // ASCII 16x32点阵
    
    FONT_AUTO = 255    // 自动匹配（中文字体=汉字字体，ASCII=对应ASCII字体）
} FontType;

// 字体配置结构
struct FontConfig {
    FontType type;
    uint32_t baseAddr;       // 基地址
    uint32_t asciiBaseAddr;  // ASCII基地址（如果不同）
    int width;               // 字符宽度
    int height;              // 字符高度
    int bytesPerChar;        // 每字符字节数
    int bytesPerRow;         // 每行字节数
    bool isAscii;            // 是否是ASCII字体
};

// 获取字体配置
const FontConfig* getFontConfig(FontType type);
FontType getDefaultHanziFont();
FontType getDefaultAsciiFont();

#endif // FONT_CONFIG_H
