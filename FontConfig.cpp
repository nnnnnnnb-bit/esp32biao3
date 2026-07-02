// FontConfig.cpp - 修正版
#include "FontConfig.h"

// 字体配置表（根据说明书第9页修正）
// FontConfig.cpp - 修正地址表
const FontConfig fontConfigs[] = {
    // 汉字字体（包含符号）
    {FONT_11x12,   0x0000,     0x0000,      11, 12, 24,  2, false},  // 0x0000
    {FONT_15x16,   0x2C9D0,    0x2C9D0,     15, 16, 32,  2, false},  // 0x2C9D0 (符号和汉字都在这)
    {FONT_24x24,   0x68190,    0x68190,     24, 24, 72,  3, false},  // 0x68190
    {FONT_32x32,   0xEDF00,    0xEDF00,     32, 32, 128, 4, false},  // 0xEDF00
    
    // 扩展字符区（专门用于标点符号和ASCII字符）
    {FONT_ASCII_5x7,   0x1DDF80,   0x1DDF80,    5,  7,  8,  1, true},   // 0x1DDF80
    {FONT_ASCII_8x16,  0x1DD780,   0x1DD780,    8, 16, 16,  1, true},   // 0x1DD780
    {FONT_ASCII_12x24, 0x1DFF00,   0x1DFF00,   12, 24, 48,  2, true},   // 0x1DFF00
    {FONT_ASCII_16x32, 0x1E5A50,   0x1E5A50,   16, 32, 64,  2, true},   // 0x1E5A50
};

const int fontConfigCount = sizeof(fontConfigs) / sizeof(FontConfig);

// 获取字体配置
const FontConfig* getFontConfig(FontType type) {
    if(type == FONT_AUTO) {
        return NULL;
    }
    
    for(int i = 0; i < fontConfigCount; i++) {
        if(fontConfigs[i].type == type) {
            return &fontConfigs[i];
        }
    }
    return &fontConfigs[1];  // 默认返回15x16
}

FontType getDefaultHanziFont() {
    return FONT_15x16;
}

FontType getDefaultAsciiFont() {
    return FONT_ASCII_8x16;
}
