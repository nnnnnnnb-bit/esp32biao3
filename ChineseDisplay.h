// ChineseDisplay.h - 简化版，使用 FontConfig.h 中的定义
#ifndef CHINESE_DISPLAY_H
#define CHINESE_DISPLAY_H

#include <Arduino.h>
#include <stdint.h>
#include "FontConfig.h"  // 包含 FontType 定义
#include "HanziMap.h"
#include "PunctuationMap.h"
#include <TFT_eSPI.h>

// 颜色定义（16位RGB565）
#define COLOR_BLACK    0x0000
#define COLOR_WHITE    0xFFFF
#define COLOR_RED      0xF800
#define COLOR_GREEN    0x07E0
#define COLOR_BLUE     0x001F
#define COLOR_YELLOW   0xFFE0
#define COLOR_CYAN     0x07FF
#define COLOR_MAGENTA  0xF81F
#define COLOR_ORANGE   0xFC00
#define COLOR_DARKGRAY    0x4A69
#define COLOR_LIGHTGRAY   0xC618
#define COLOR_GRAY        0x7BEF
#define COLOR_TOUMING     0x1145

extern TFT_eSPI tft;

// 字符类型枚举
typedef enum {
    CHAR_UNKNOWN = 0,
    CHAR_HANZI,
    CHAR_PUNCTUATION,
    CHAR_ASCII,
    CHAR_CONTROL  // 新增：控制字符（空格、换行、制表符等）
} CharType;

// 文本对齐方式
typedef enum {
    ALIGN_LEFT = 0,
    ALIGN_CENTER,
    ALIGN_RIGHT
} TextAlign;

// 显示配置结构
typedef struct {
    FontType hanziFont;      // 汉字字体
    FontType asciiFont;      // ASCII字体
    uint16_t color;          // 文字颜色
    uint16_t bgColor;        // 背景颜色
    int spacing;             // 字间距
    TextAlign align;         // 对齐方式
    bool autoWrap;           // 自动换行
} DisplayConfig;

// ========== 初始化函数 ==========
void initScreen();
void initFontChip(int csPin = 15, int sckPin = 14, int mosiPin = 13, int misoPin = 12);

// ========== 基础显示函数 ==========
// 显示单个字符（自动判断类型）
void displayChar(int x, int y, const char* utf8Char, uint16_t color, uint16_t bgColor, FontType font = FONT_AUTO);
// 显示GB2312编码字符
void displayCharByCode(int x, int y, uint16_t gb2312Code, uint16_t color, uint16_t bgColor, FontType font = FONT_15x16);
// 显示文本
void displayText(int x, int y, const char* text, uint16_t color, uint16_t bgColor);

// ========== 配置函数 ==========
void setHanziFont(FontType font);
void setAsciiFont(FontType font);
void setTextColor(uint16_t color, uint16_t bgColor = COLOR_BLACK);
void setCharSpacing(int spacing);
void setTextAlign(TextAlign align);
void setAutoWrap(bool enable);
void clearScreen(uint16_t bgColor = COLOR_BLACK);

void readFontData(uint32_t addr, uint8_t* buffer, int length);
void displayBitmap(int x, int y, uint8_t* bitmap, const FontConfig* fontConfig, uint16_t color, uint16_t bgColor);

// ========== 高级功能 ==========
void displayTextCenter(int centerX, int y, const char* text, uint16_t color, uint16_t bgColor);
int calculateTextWidth(const char* text, FontType hanziFont = FONT_AUTO, FontType asciiFont = FONT_AUTO);
void displayTextWithFont(int x, int y, const char* text, uint16_t color, uint16_t bgColor, FontType hanziFont, FontType asciiFont);

void debugSymbol(const char* symbol, FontType fontType = FONT_15x16);
void testExtendedChars();
void testPunctuationInExtended();
void displayExtendedPunctuation(int x, int y, const char* symbol, uint16_t color, uint16_t bgColor);
// ChineseDisplay.h - 添加测试函数声明
void scanExtendedChars();
void showMappedCharacters();

void displayTextScaled(int x, int y, const char* text, uint16_t color, uint16_t bgColor, float scale);
void displayCharScaled(int x, int y, const char* utf8Char, uint16_t color, uint16_t bgColor, float scale);
void displayTextEnhanced(int x, int y, const char* text, uint16_t color, uint16_t bgColor, int size);

void displayTextWithFormat(int x, int y, const char* text, uint16_t color, uint16_t bgColor, TextAlign align = ALIGN_LEFT, bool autoWrap = true, int maxWidth = 240);

void displayChineseText(int x, int y, const char* text, uint16_t color, uint16_t bgColor);
void displayMixedText(int x, int y, const char* text, uint16_t color, uint16_t bgColor);

int findHanziByPinyin(const char* pinyin, uint16_t* outCodes, int maxCount);
#endif // CHINESE_DISPLAY_H
