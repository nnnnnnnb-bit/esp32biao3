// ChineseDisplay.cpp - 最终简化版
#include "ChineseDisplay.h"
#include "HanziMap.h"
#include "PunctuationMap.h"
#include "FontConfig.h"
#include <TFT_eSPI.h>
#include <string.h>

TFT_eSPI tft;

// 全局配置
static DisplayConfig config = {
    .hanziFont = FONT_15x16,
    .asciiFont = FONT_ASCII_8x16,
    .color = COLOR_WHITE,
    .bgColor = COLOR_BLACK,
    .spacing = 2,
    .align = ALIGN_LEFT,
    .autoWrap = false
};

// 字库芯片引脚
static int fontCS, fontSCK, fontMOSI, fontMISO;

static SPIClass *hspi = NULL;  // 指向第二个 SPI 的指针

// ========== 工具函数 ==========

// 判断UTF-8字符长度
static int getUtf8CharLength(char firstByte) {
    if ((firstByte & 0x80) == 0x00) return 1;      // ASCII
    if ((firstByte & 0xE0) == 0xC0) return 2;      // 2字节UTF-8
    if ((firstByte & 0xF0) == 0xE0) return 3;      // 3字节UTF-8（中文）
    return 1;
}

// 获取字符类型
static CharType getCharType(const char* utf8Char) {
    // 如果是单字节字符
    if(strlen(utf8Char) == 1) {
        uint8_t c = utf8Char[0];
        
        // 检查是否是控制字符
        if(c <= 0x1F || c == 0x7F || c == 0x20) {
            return CHAR_CONTROL;
        }
        
        // 检查是否是ASCII（可打印字符）
        if(c >= 32 && c <= 126) {
            return CHAR_ASCII;
        }
    }
    
    // 检查是否是汉字
    if(findHanziCode(utf8Char) != 0) {
        return CHAR_HANZI;
    }
    
    // 检查是否是标点符号
    if(findPunctuationCode(utf8Char) != 0) {
        return CHAR_PUNCTUATION;
    }
    
    return CHAR_UNKNOWN;
}

// 获取字符的GB2312编码
static uint16_t getCharGB2312Code(const char* utf8Char) {

    CharType type = getCharType(utf8Char);
    if(type == CHAR_CONTROL) return 0;
    // 先检查汉字
    uint16_t code = findHanziCode(utf8Char);
    if(code != 0) return code;
    
    // 再检查标点符号
    code = findPunctuationCode(utf8Char);
    if(code != 0) return code;
    
    // ASCII字符：GB2312用高字节=0
    if(strlen(utf8Char) == 1) {
        uint8_t ascii = utf8Char[0];
        if(ascii >= 32 && ascii <= 126) {
            return ((uint16_t)ascii << 8) | ascii;
        }
    }
    
    return 0;
}

// ========== 字库芯片操作函数 ==========

static void fontSendByte(uint8_t data) {
    for(int i = 0; i < 8; i++) {
        digitalWrite(fontSCK, LOW);
        digitalWrite(fontMOSI, (data & 0x80) ? HIGH : LOW);
        digitalWrite(fontSCK, HIGH);
        digitalWrite(fontSCK, LOW);
        data <<= 1;
    }
}

static uint8_t fontReadByte() {
    uint8_t data = 0;
    for(int i = 0; i < 8; i++) {
        digitalWrite(fontSCK, HIGH);
        data = (data << 1) | digitalRead(fontMISO);
        digitalWrite(fontSCK, LOW);
    }
    return data;
}

static uint32_t calculateCharAddress(uint16_t gb2312Code, const FontConfig* fontConfig) {
    if(!fontConfig) return 0;
    
    uint8_t high = gb2312Code >> 8;
    uint8_t low = gb2312Code & 0xFF;
    uint32_t offset = 0;
    
    if(fontConfig->isAscii) {
        // ASCII字符处理（保持不变）
        if(high == low && high >= 0x20 && high <= 0x7F) {
            offset = (high - 0x20) * fontConfig->bytesPerChar;
            return fontConfig->baseAddr + offset;
        }
        return 0;
    } else {
        // GB2312字符处理（包括汉字和符号）
        // 根据说明书第9页的算法：
        // BaseAdd=0x2C9D0;
        // if(MSB >=0xA1 && MSB <= 0xa9 && LSB >=0xA1)
        //     Address =((MSB - 0xA1)*94 + (LSB - 0xA1))*32+ BaseAdd;
        // else if(MSB >=0xB0 && MSB <= 0xF7 && LSB >=0xA1)
        //     Address =((MSB - 0xB0)*94 + (LSB - 0xA1)+ 846)*32+ BaseAdd;
        
        // 检查是否在GB2312范围内
        if(high >= 0xA1 && high <= 0xFE && low >= 0xA1 && low <= 0xFE) {
            if(high >= 0xA1 && high <= 0xA9) {
                // 符号区（1-9区）
                offset = ((high - 0xA1) * 94 + (low - 0xA1)) * fontConfig->bytesPerChar;
            }
            else if(high >= 0xB0 && high <= 0xF7) {
                // 汉字区（16-87区）
                offset = ((high - 0xB0) * 94 + (low - 0xA1) + 846) * fontConfig->bytesPerChar;
            }
            else {
                // 10-15区是空区，不应该出现
                return 0;
            }
            
            return fontConfig->baseAddr + offset;
        }
        
        return 0;
    }
}

// 读取字库数据
void readFontData(uint32_t addr, uint8_t* buffer, int length) {
    digitalWrite(fontCS, LOW);
    hspi->transfer(0x03);                 // 发送读命令
    hspi->transfer((addr >> 16) & 0xFF);
    hspi->transfer((addr >> 8) & 0xFF);
    hspi->transfer(addr & 0xFF);
    for (int i = 0; i < length; i++) {
        buffer[i] = hspi->transfer(0x00);  // 读取数据
    }
    digitalWrite(fontCS, HIGH);
}

// 显示点阵数据
// 显示点阵数据（优化版）
void displayBitmap(int x, int y, uint8_t* bitmap, const FontConfig* fontConfig, uint16_t color, uint16_t bgColor) {
    if(!fontConfig) return;
    
    int width = fontConfig->width;
    int height = fontConfig->height;
    int bytesPerRow = fontConfig->bytesPerRow;
    
    // 非透明背景：使用批量绘制，速度提升5~10倍
    if (bgColor != COLOR_TOUMING) {
        // 准备像素缓冲区（RGB565格式）
        uint16_t pixelBuffer[width * height];
        int idx = 0;
        for (int row = 0; row < height; row++) {
            for (int col = 0; col < bytesPerRow; col++) {
                uint8_t byteData = bitmap[row * bytesPerRow + col];
                // 每字节处理8个位（高位在前，与原始逻辑一致：bit从高位到低位）
                for (int bit = 7; bit >= 0; bit--) {
                    int pixelX = x + col * 8 + (7 - bit);
                    if (pixelX >= x + width) break; // 超出实际宽度则跳过该位
                    if (pixelX >= 0 && pixelX < 240 && y + row >= 0 && y + row < 240) {
                        if (byteData & (1 << bit)) {
                            pixelBuffer[idx++] = color;
                        } else {
                            pixelBuffer[idx++] = bgColor;
                        }
                    } else {
                        // 边界外像素：填充bgColor以保持数组索引连续（实际不会被绘制）
                        pixelBuffer[idx++] = bgColor;
                    }
                }
            }
        }
        // 批量发送像素数据（带SPI事务加速）
        tft.startWrite();
        tft.setAddrWindow(x, y, width, height);
        tft.pushPixels(pixelBuffer, width * height);
        tft.endWrite();
    } 
    // 透明背景：保持原逻辑，但加入SPI事务批处理减少通信开销
    else {
        tft.startWrite();  // 开启SPI连续传输模式
        for (int row = 0; row < height; row++) {
            for (int col = 0; col < bytesPerRow; col++) {
                uint8_t byteData = bitmap[row * bytesPerRow + col];
                for (int bit = 0; bit < 8; bit++) {
                    int pixelX = x + col * 8 + (7 - bit);
                    int pixelY = y + row;
                    if (pixelX < x + width && pixelX >= 0 && pixelX < 240 && 
                        pixelY >= 0 && pixelY < 240) {
                        if (byteData & (1 << bit)) {
                            tft.drawPixel(pixelX, pixelY, color);
                        }
                        // 透明背景：不绘制背景点
                    }
                }
            }
        }
        tft.endWrite();    // 结束SPI连续传输
    }
}

// ChineseDisplay.cpp - 添加控制字符处理函数
static void handleControlCharacter(uint8_t controlChar, int &x, int &y, uint16_t color, uint16_t bgColor) {
    // 根据控制字符类型处理
    switch(controlChar) {
        case 0x20:  // 空格 (space)
            // 什么都不做，只留空（由调用者移动位置）
            break;
            
        case 0x09:  // 制表符 (tab)
            // Tab通常等于4个空格宽度
            // 使用当前字体计算宽度
            {
                const FontConfig* fontConfig = getFontConfig(config.asciiFont);
                if(fontConfig) {
                    x += fontConfig->width * 4;
                } else {
                    x += 15 * 4;  // 默认15像素宽度 * 4个
                }
            }
            break;
            
        case 0x0A:  // 换行 (LF - Line Feed)
            // 换行（需要在displayText中处理上下文）
            // 这里只做标记，实际换行在displayText中处理
            break;
            
        case 0x0D:  // 回车 (CR - Carriage Return)
            // 回车（通常与LF一起使用）
            break;
            
        case 0x08:  // 退格 (backspace)
            // 退格 - 向左移动一个字符位置
            {
                const FontConfig* fontConfig = getFontConfig(config.asciiFont);
                if(fontConfig) {
                    x -= fontConfig->width;
                } else {
                    x -= 15;
                }
                // 清除该位置的字符（可选）
                tft.fillRect(x, y, 15, 16, bgColor);
            }
            break;
            
        default:
            // 其他控制字符，显示一个特殊标记（可选）
            // tft.fillRect(x, y, 8, 8, COLOR_MAGENTA);
            break;
    }
}

// ========== 公共显示函数 ==========

void initScreen() {
    tft.init();
    tft.setRotation(0);
    tft.fillScreen(config.bgColor);
    Serial.println("[ChineseDisplay] 屏幕初始化完成");
}

void initFontChip(int csPin, int sckPin, int mosiPin, int misoPin) {
    fontCS = csPin;
    pinMode(fontCS, OUTPUT);
    digitalWrite(fontCS, HIGH);

    // 初始化 HSPI，并设置自定义引脚（若使用默认引脚可不传参数）
    hspi = new SPIClass(HSPI);
    hspi->begin(sckPin, misoPin, mosiPin, csPin);  // SCK, MISO, MOSI, SS（CS 可不传）
    hspi->setDataMode(SPI_MODE0);
    hspi->setClockDivider(SPI_CLOCK_DIV2);  // 40 MHz（ESP32 系统时钟 80MHz 时）
}

// 显示ASCII字符（使用扩展字符区）
static void displayAsciiChar(int x, int y, char ascii, uint16_t color, uint16_t bgColor) {
    // ASCII字符在扩展字符区中的索引
    int index = -1;
    
    if(ascii >= '!' && ascii <= '/') {
        index = ascii - '!'; // '!'是索引0
    } else if(ascii >= '0' && ascii <= '9') {
        index = ascii - '0' + 15; // '0'是索引15
    } else if(ascii >= ':' && ascii <= '@') {
        // 冒号: 索引16? 需要根据实际测试
        // 这里简单处理
        index = ascii - ':' + 16;
    } else if(ascii >= 'A' && ascii <= 'Z') {
        // 大写字母
        index = ascii - 'A' + 26;
    } else if(ascii >= 'a' && ascii <= 'z') {
        // 小写字母
        index = ascii - 'a' + 52;
    }
    
    if(index >= 0) {
        uint32_t baseAddr = 0x1DD790; // 8X16点国标扩展字符
        int bytesPerChar = 16;
        uint32_t addr = baseAddr + index * bytesPerChar;
        
        // 读取点阵数据
        uint8_t bitmap[16];
        readFontData(addr, bitmap, bytesPerChar);
        
        const FontConfig* fontConfig = getFontConfig(FONT_ASCII_8x16);
        if(fontConfig) {
            // 居中显示（8x16在15x16布局中）
            int offsetX = (15 - 8) / 2;
            displayBitmap(x + offsetX, y, bitmap, fontConfig, color, bgColor);
            return;
        }
    }
    
    // 如果无法显示，使用默认字体
    const FontConfig* fontConfig = getFontConfig(FONT_ASCII_8x16);
    if(fontConfig) {
        // 使用ASCII字体的地址计算
        uint32_t addr = fontConfig->baseAddr + (ascii - 0x20) * fontConfig->bytesPerChar;
        uint8_t* bitmap = new uint8_t[fontConfig->bytesPerChar];
        readFontData(addr, bitmap, fontConfig->bytesPerChar);
        
        int offsetX = (15 - 8) / 2;
        displayBitmap(x + offsetX, y, bitmap, fontConfig, color, bgColor);
        
        delete[] bitmap;
        return;
    }
    
    // 最后的手段：显示方块
    tft.fillRect(x, y, 15, 16, COLOR_RED);
}

// 显示单个字符
void displayChar(int x, int y, const char* utf8Char, uint16_t color, uint16_t bgColor, FontType font) {
    // 获取字符类型
    CharType type = getCharType(utf8Char);

    if(type == CHAR_CONTROL) {
        handleControlCharacter(utf8Char[0], x, y, color, bgColor);
        return;
    }
    
    // 获取GB2312编码
    uint16_t gb2312Code = getCharGB2312Code(utf8Char);
    if(gb2312Code == 0) {
        // 如果没找到编码，显示红色方块
        tft.fillRect(x, y, 16, 16, COLOR_RED);
        return;
    }
    
    // 获取字体配置
    const FontConfig* fontConfig;
    if(font != FONT_AUTO) {
        // 如果指定了字体，使用指定的字体
        fontConfig = getFontConfig(font);
    } else {
        // 如果没指定字体（使用AUTO），根据字符类型使用配置的字体
        if(type == CHAR_ASCII) {
            fontConfig = getFontConfig(config.asciiFont);
        } else {
            fontConfig = getFontConfig(config.hanziFont);
        }
    }
    
    if(!fontConfig) {
        // 如果字体配置没找到，使用15x16字体
        fontConfig = getFontConfig(FONT_15x16);
    }
    
    // 计算地址
    uint32_t addr = calculateCharAddress(gb2312Code, fontConfig);
    if(addr == 0) {
        // 如果地址计算失败，显示黄色方块
        tft.fillRect(x, y, fontConfig->width, fontConfig->height, COLOR_YELLOW);
        return;
    }
    
    // 读取点阵数据
    uint8_t* bitmap = new uint8_t[fontConfig->bytesPerChar];
    readFontData(addr, bitmap, fontConfig->bytesPerChar);
    
    // 检查数据是否有效（不是全0或全FF）
    bool isValid = false;
    for(int i = 0; i < fontConfig->bytesPerChar; i++) {
        if(bitmap[i] != 0x00 && bitmap[i] != 0xFF) {
            isValid = true;
            break;
        }
    }
    
    if(isValid) {
        // 显示点阵
        displayBitmap(x, y, bitmap, fontConfig, color, bgColor);
    } else {
        // 数据显示无效，显示橙色方块
        tft.fillRect(x, y, fontConfig->width, fontConfig->height, COLOR_ORANGE);
    }
    
    delete[] bitmap;
}

// 显示GB2312编码字符
void displayCharByCode(int x, int y, uint16_t gb2312Code, uint16_t color, uint16_t bgColor, FontType font) {
    // 如果指定了字体，使用指定的，否则使用配置的汉字字体
    FontType actualFont = (font == FONT_AUTO) ? config.hanziFont : font;
    
    const FontConfig* fontConfig = getFontConfig(actualFont);
    if(!fontConfig) {
        tft.fillRect(x, y, 16, 16, COLOR_RED);
        return;
    }
    
    uint32_t addr = calculateCharAddress(gb2312Code, fontConfig);
    if(addr == 0) {
        tft.fillRect(x, y, fontConfig->width, fontConfig->height, COLOR_YELLOW);
        return;
    }
    
    uint8_t* bitmap = new uint8_t[fontConfig->bytesPerChar];
    readFontData(addr, bitmap, fontConfig->bytesPerChar);
    
    displayBitmap(x, y, bitmap, fontConfig, color, bgColor);
    
    delete[] bitmap;
}

// 显示文本
// 显示文本（支持换行和控制字符）
void displayText(int x, int y, const char* text, uint16_t color, uint16_t bgColor) {
    int currentX = x;
    int currentY = y;
    int lineHeight = 0;
    int startX = x;  // 保存起始X坐标用于换行
    
    int i = 0;
    while(text[i] != '\0') {
        // 提取UTF-8字符
        int charLen = getUtf8CharLength(text[i]);
        char utf8Char[5] = {0};
        strncpy(utf8Char, &text[i], charLen);
        
        // 获取字符类型
        CharType type = getCharType(utf8Char);
        
        // 处理换行符
        if(type == CHAR_CONTROL && utf8Char[0] == 0x0A) {
            // 换行：X坐标回到起始位置，Y坐标增加行高
            currentX = startX;
            if(lineHeight == 0) {
                // 如果没有计算过行高，使用默认值
                const FontConfig* fontConfig = getFontConfig(config.hanziFont);
                lineHeight = fontConfig ? fontConfig->height + 2 : 18;
            }
            currentY += lineHeight;
            i += charLen;
            continue;
        }
        
        // 处理回车符（通常与换行一起使用）
        if(type == CHAR_CONTROL && utf8Char[0] == 0x0D) {
            // 如果是CRLF组合（\r\n），跳过CR
            if(text[i+1] == '\n') {
                i += charLen;
                continue;
            }
            // 单独的回车：X坐标回到起始位置
            currentX = startX;
            i += charLen;
            continue;
        }
        
        // 处理空格
        if(type == CHAR_CONTROL && utf8Char[0] == 0x20) {
            // 计算空格宽度
            int spaceWidth;
            const FontConfig* fontConfig = getFontConfig(config.asciiFont);
            if(fontConfig) {
                spaceWidth = fontConfig->width;
            } else {
                spaceWidth = 8;  // 默认8像素
            }
            
            // 换行检查
            if(config.autoWrap && currentX + spaceWidth > 240) {
                currentX = startX;
                if(lineHeight == 0) {
                    const FontConfig* hzFontConfig = getFontConfig(config.hanziFont);
                    lineHeight = hzFontConfig ? hzFontConfig->height + 2 : 18;
                }
                currentY += lineHeight;
            } else {
                currentX += spaceWidth + config.spacing;
            }
            
            i += charLen;
            continue;
        }
        
        // 处理制表符
        if(type == CHAR_CONTROL && utf8Char[0] == 0x09) {
            // Tab宽度 = 4个空格
            int tabWidth;
            const FontConfig* fontConfig = getFontConfig(config.asciiFont);
            if(fontConfig) {
                tabWidth = fontConfig->width * 4;
            } else {
                tabWidth = 8 * 4;  // 默认32像素
            }
            
            // 换行检查
            if(config.autoWrap && currentX + tabWidth > 240) {
                currentX = startX;
                if(lineHeight == 0) {
                    const FontConfig* hzFontConfig = getFontConfig(config.hanziFont);
                    lineHeight = hzFontConfig ? hzFontConfig->height + 2 : 18;
                }
                currentY += lineHeight;
            } else {
                currentX += tabWidth;
            }
            
            i += charLen;
            continue;
        }
        
        // 获取字体配置
        const FontConfig* fontConfig;
        if(type == CHAR_ASCII) {
            fontConfig = getFontConfig(config.asciiFont);
        } else if(type == CHAR_CONTROL) {
            // 其他控制字符，跳过
            i += charLen;
            continue;
        } else {
            fontConfig = getFontConfig(config.hanziFont);
        }
        
        if(!fontConfig) {
            i += charLen;
            continue;
        }
        
        // 更新行高
        if(fontConfig->height > lineHeight) {
            lineHeight = fontConfig->height;
        }
        
        // 换行检查
        if(config.autoWrap && currentX + fontConfig->width + config.spacing > 240) {
            currentX = startX;
            currentY += lineHeight + 2;
            lineHeight = fontConfig->height;  // 重置为新行的行高
        }
        
        // 显示字符
        displayChar(currentX, currentY, utf8Char, color, bgColor, FONT_AUTO);
        
        // 移动到下一个位置
        currentX += fontConfig->width + config.spacing;
        
        i += charLen;
    }
}

// ========== 配置函数 ==========

void setHanziFont(FontType font) {
    config.hanziFont = font;
}

void setAsciiFont(FontType font) {
    config.asciiFont = font;
}

void setTextColor(uint16_t color, uint16_t bgColor) {
    config.color = color;
    config.bgColor = bgColor;
}

void setCharSpacing(int spacing) {
    config.spacing = spacing;
}

void setTextAlign(TextAlign align) {
    config.align = align;
}

void setAutoWrap(bool enable) {
    config.autoWrap = enable;
}

void clearScreen(uint16_t bgColor) {
    config.bgColor = bgColor;
    tft.fillScreen(bgColor);
}

// ========== 高级功能 ==========

int calculateTextWidth(const char* text, FontType hanziFont, FontType asciiFont) {
    int totalWidth = 0;
    int i = 0;
    
    while(text[i] != '\0') {
        // 提取UTF-8字符
        int charLen = getUtf8CharLength(text[i]);
        char utf8Char[5] = {0};
        strncpy(utf8Char, &text[i], charLen);
        
        // 获取字符类型
        CharType type = getCharType(utf8Char);
        
        // 获取字体配置
        const FontConfig* fontConfig;
        if(type == CHAR_ASCII) {
            // 如果指定了ASCII字体，使用指定的，否则使用配置的
            fontConfig = getFontConfig(asciiFont == FONT_AUTO ? config.asciiFont : asciiFont);
        } else {
            // 如果指定了汉字字体，使用指定的，否则使用配置的
            fontConfig = getFontConfig(hanziFont == FONT_AUTO ? config.hanziFont : hanziFont);
        }
        
        if(fontConfig) {
            totalWidth += fontConfig->width + config.spacing;
        }
        
        i += charLen;
    }
    
    // 减去最后一个字符的间距
    if(totalWidth > 0) {
        totalWidth -= config.spacing;
    }
    
    return totalWidth;
}

void displayTextCenter(int centerX, int y, const char* text, uint16_t color, uint16_t bgColor) {
    int textWidth = calculateTextWidth(text);
    int startX = centerX - textWidth / 2;
    displayText(startX, y, text, color, bgColor);
}

// 公共调试函数
// ChineseDisplay.cpp - 修复debugSymbol函数
void debugSymbol(const char* symbol, FontType fontType) {
    if (!Serial) return;
    
    Serial.print("[DEBUG] 测试符号: \"");
    Serial.print(symbol);
    Serial.print("\"");
    
    // 获取字符类型以选择合适的字体
    CharType charType = getCharType(symbol);
    const FontConfig* fontConfig;
    
    if (charType == CHAR_ASCII) {
        fontConfig = getFontConfig(FONT_ASCII_8x16);
        Serial.print(" -> 类型: ASCII");
    } else if (charType == CHAR_PUNCTUATION || charType == CHAR_HANZI) {
        if(fontType == FONT_AUTO) {
            // 使用配置的字体
            fontConfig = getFontConfig(config.hanziFont);
        } else {
            // 使用指定的字体
            fontConfig = getFontConfig(fontType);
        }
        Serial.print(" -> 类型: ");
        Serial.print(charType == CHAR_PUNCTUATION ? "标点" : "汉字");
    } else {
        Serial.print(" -> 类型: 未知");
        return;
    }
    
    if (!fontConfig) {
        Serial.println(" -> 字体配置未找到");
        return;
    }
    
    // 获取编码
    uint16_t gb2312Code = 0;
    if (charType == CHAR_PUNCTUATION) {
        gb2312Code = findPunctuationCode(symbol);
    } else if (charType == CHAR_HANZI) {
        gb2312Code = findHanziCode(symbol);
    } else if (charType == CHAR_ASCII && strlen(symbol) == 1) {
        uint8_t ascii = symbol[0];
        gb2312Code = (ascii << 8) | ascii;
    }
    
    if (gb2312Code == 0) {
        Serial.println(" -> 未找到编码");
        return;
    }
    
    Serial.print(" -> GB2312: 0x");
    Serial.print(gb2312Code, HEX);
    
    // 计算地址
    uint32_t addr = calculateCharAddress(gb2312Code, fontConfig);
    Serial.print(" -> 地址: 0x");
    Serial.print(addr, HEX);
    
    if (addr == 0) {
        Serial.println(" -> 地址计算失败");
        return;
    }
    
    Serial.print(" -> 字体: ");
    Serial.print(fontConfig->width);
    Serial.print("x");
    Serial.print(fontConfig->height);
    Serial.print(" -> 字节数: ");
    Serial.print(fontConfig->bytesPerChar);
    Serial.println();
    
    // 读取并显示点阵数据
    uint8_t* bitmap = new uint8_t[fontConfig->bytesPerChar];
    readFontData(addr, bitmap, fontConfig->bytesPerChar);
    
    Serial.print("   点阵数据(前16字节): ");
    for (int i = 0; i < min(16, fontConfig->bytesPerChar); i++) {
        if (bitmap[i] < 0x10) Serial.print("0");
        Serial.print(bitmap[i], HEX);
        Serial.print(" ");
    }
    Serial.println();
    
    // 将点阵数据转换为可视化的点阵图
    Serial.println("   点阵预览:");
    int width = fontConfig->width;
    int height = fontConfig->height;
    int bytesPerRow = fontConfig->bytesPerRow;
    
    // 显示前min(16, height)行
    for (int row = 0; row < min(16, height); row++) {
        Serial.print("   ");
        for (int col = 0; col < bytesPerRow; col++) {
            uint8_t byteData = bitmap[row * bytesPerRow + col];
            for (int bit = 0; bit < 8; bit++) {
                int pixelX = col * 8 + (7 - bit);
                if (pixelX < width) {
                    Serial.print((byteData & (1 << bit)) ? "█" : " ");
                }
            }
        }
        Serial.print(" |"); // 行分隔符
        Serial.println();
    }
    
    delete[] bitmap;
}

void displayTextWithFont(int x, int y, const char* text, uint16_t color, uint16_t bgColor, FontType hanziFont, FontType asciiFont) {
    // 保存原来的配置
    FontType oldHanziFont = config.hanziFont;
    FontType oldAsciiFont = config.asciiFont;
    
    // 设置新的字体
    if(hanziFont != FONT_AUTO) {
        config.hanziFont = hanziFont;
    }
    if(asciiFont != FONT_AUTO) {
        config.asciiFont = asciiFont;
    }
    
    // 显示文本
    displayText(x, y, text, color, bgColor);
    
    // 恢复原来的配置
    config.hanziFont = oldHanziFont;
    config.asciiFont = oldAsciiFont;
}


// 最近邻插值放大
void displayCharScaled(int x, int y, const char* utf8Char, uint16_t color, uint16_t bgColor, float scale) {
    // 获取字符类型
    CharType type = getCharType(utf8Char);
    
    // 根据字符类型选择基础字库
    const FontConfig* baseFont;
    uint16_t gb2312Code = 0;
    uint32_t addr = 0;
    
    if(type == CHAR_ASCII) {
        // ASCII字符：使用ASCII字库
        if(scale <= 1.0) {
            baseFont = getFontConfig(config.asciiFont);
        } else {
            // 放大时使用最大的ASCII字库
            baseFont = getFontConfig(FONT_ASCII_16x32);
        }
        
        // ASCII字符的处理方式
        uint8_t ascii = utf8Char[0];
        if(ascii >= 0x20 && ascii <= 0x7E) {
            // 计算ASCII字符地址
            addr = baseFont->baseAddr + (ascii - 0x20) * baseFont->bytesPerChar;
        } else {
            // 非打印字符，显示方块
            tft.fillRect(x, y, (int)(baseFont->width * scale), (int)(baseFont->height * scale), COLOR_RED);
            return;
        }
    } 
    else if(type == CHAR_PUNCTUATION || type == CHAR_HANZI) {
        // 标点和汉字：使用汉字字库
        if(scale <= 1.0) {
            baseFont = getFontConfig(config.hanziFont);
        } else {
            // 放大时使用最大的汉字字库
            baseFont = getFontConfig(FONT_32x32);
        }
        
        // 获取GB2312编码
        if(type == CHAR_PUNCTUATION) {
            gb2312Code = findPunctuationCode(utf8Char);
        } else {
            gb2312Code = findHanziCode(utf8Char);
        }
        
        if(gb2312Code == 0) {
            // 如果没找到编码，显示黄色方块
            tft.fillRect(x, y, (int)(baseFont->width * scale), (int)(baseFont->height * scale), COLOR_YELLOW);
            return;
        }
        
        // 计算地址
        addr = calculateCharAddress(gb2312Code, baseFont);
        if(addr == 0) {
            tft.fillRect(x, y, (int)(baseFont->width * scale), (int)(baseFont->height * scale), COLOR_YELLOW);
            return;
        }
    }
    else {
        // 未知字符类型
        tft.fillRect(x, y, (int)(16 * scale), (int)(16 * scale), COLOR_RED);
        return;
    }
    
    if(!baseFont) {
        tft.fillRect(x, y, (int)(16 * scale), (int)(16 * scale), COLOR_RED);
        return;
    }
    
    // 读取点阵数据
    uint8_t* bitmap = new uint8_t[baseFont->bytesPerChar];
    readFontData(addr, bitmap, baseFont->bytesPerChar);
    
    // 检查数据是否有效
    bool isValid = false;
    bool allZero = true;
    bool allFF = true;
    
    for(int i = 0; i < baseFont->bytesPerChar; i++) {
        if(bitmap[i] != 0x00) allZero = false;
        if(bitmap[i] != 0xFF) allFF = false;
        if(bitmap[i] != 0x00 && bitmap[i] != 0xFF) {
            isValid = true;
        }
    }
    
    if(!isValid && !allZero && !allFF) {
        // 可能包含随机数据，但仍然尝试显示
        isValid = true;
    }
    
    if(!isValid) {
        delete[] bitmap;
        if(allZero) {
            tft.fillRect(x, y, (int)(baseFont->width * scale), (int)(baseFont->height * scale), COLOR_BLUE);
        } else if(allFF) {
            tft.fillRect(x, y, (int)(baseFont->width * scale), (int)(baseFont->height * scale), COLOR_GREEN);
        } else {
            tft.fillRect(x, y, (int)(baseFont->width * scale), (int)(baseFont->height * scale), COLOR_ORANGE);
        }
        return;
    }
    
    // 放大显示点阵
    int baseWidth = baseFont->width;
    int baseHeight = baseFont->height;
    int bytesPerRow = baseFont->bytesPerRow;
    
    // 简单的最近邻插值放大
    for(int row = 0; row < baseHeight; row++) {
        for(int colByte = 0; colByte < bytesPerRow; colByte++) {
            uint8_t byteData = bitmap[row * bytesPerRow + colByte];
            
            for(int bit = 0; bit < 8; bit++) {
                int pixelCol = colByte * 8 + (7 - bit);
                if(pixelCol >= baseWidth) continue;  // 超过实际宽度
                
                // 判断原始像素是否点亮
                bool isPixelOn = (byteData & (1 << bit)) != 0;
                
                // 计算放大后的区域
                int scaledX = x + (int)(pixelCol * scale);
                int scaledY = y + (int)(row * scale);
                
                // 绘制放大后的像素块
                if(scale <= 1.5) {
                    // 小倍率放大：直接画点
                    if(isPixelOn) {
                        tft.drawPixel(scaledX, scaledY, color);
                    } else {
                        tft.drawPixel(scaledX, scaledY, bgColor);
                    }
                } else {
                    // 大倍率放大：画方块
                    int blockSize = (int)scale;
                    if(blockSize < 2) blockSize = 2;
                    
                    for(int sy = 0; sy < blockSize; sy++) {
                        for(int sx = 0; sx < blockSize; sx++) {
                            int drawX = scaledX + sx;
                            int drawY = scaledY + sy;
                            
                            if(isPixelOn) {
                                tft.drawPixel(drawX, drawY, color);
                            } else {
                                tft.drawPixel(drawX, drawY, bgColor);
                            }
                        }
                    }
                }
            }
        }
    }
    
    delete[] bitmap;
}

// 专门为ASCII字符优化的放大函数
void displayAsciiScaled(int x, int y, char asciiChar, uint16_t color, uint16_t bgColor, float scale) {
    if(asciiChar < 0x20 || asciiChar > 0x7E) {
        // 非打印字符
        tft.fillRect(x, y, (int)(8 * scale), (int)(16 * scale), COLOR_RED);
        return;
    }
    
    // 选择基础字库
    const FontConfig* baseFont;
    if(scale <= 1.0) {
        baseFont = getFontConfig(config.asciiFont);
    } else {
        // 放大时使用最大的ASCII字库
        baseFont = getFontConfig(FONT_ASCII_16x32);
    }
    
    if(!baseFont) {
        baseFont = getFontConfig(FONT_ASCII_8x16);
    }
    
    // 计算地址
    uint32_t addr = baseFont->baseAddr + (asciiChar - 0x20) * baseFont->bytesPerChar;
    
    // 读取点阵数据
    uint8_t* bitmap = new uint8_t[baseFont->bytesPerChar];
    readFontData(addr, bitmap, baseFont->bytesPerChar);
    
    // 放大显示
    int baseWidth = baseFont->width;
    int baseHeight = baseFont->height;
    int bytesPerRow = baseFont->bytesPerRow;
    
    for(int row = 0; row < baseHeight; row++) {
        for(int colByte = 0; colByte < bytesPerRow; colByte++) {
            uint8_t byteData = bitmap[row * bytesPerRow + colByte];
            
            for(int bit = 0; bit < 8; bit++) {
                int pixelCol = colByte * 8 + (7 - bit);
                if(pixelCol >= baseWidth) continue;
                
                // 判断原始像素是否点亮
                bool isPixelOn = (byteData & (1 << bit)) != 0;
                
                // 计算放大后的位置
                int scaledX = x + (int)(pixelCol * scale);
                int scaledY = y + (int)(row * scale);
                
                // 绘制放大像素
                if(scale <= 1.0) {
                    // 不放大或缩小
                    if(isPixelOn) {
                        tft.drawPixel(scaledX, scaledY, color);
                    } else {
                        tft.drawPixel(scaledX, scaledY, bgColor);
                    }
                } else {
                    // 放大：绘制方块
                    int blockSize = max(1, (int)scale);
                    for(int sy = 0; sy < blockSize; sy++) {
                        for(int sx = 0; sx < blockSize; sx++) {
                            int drawX = scaledX + sx;
                            int drawY = scaledY + sy;
                            
                            if(isPixelOn) {
                                tft.drawPixel(drawX, drawY, color);
                            } else {
                                tft.drawPixel(drawX, drawY, bgColor);
                            }
                        }
                    }
                }
            }
        }
    }
    
    delete[] bitmap;
}

// 修正的文本放大函数，正确处理混合字符
// 显示放大文本（支持控制字符）
void displayTextScaled(int x, int y, const char* text, uint16_t color, uint16_t bgColor, float scale) {
    int currentX = x;
    int currentY = y;
    int lineHeight = 0;
    int startX = x;  // 保存起始X坐标用于换行
    
    int i = 0;
    while(text[i] != '\0') {
        // 提取UTF-8字符
        int charLen = getUtf8CharLength(text[i]);
        char utf8Char[5] = {0};
        strncpy(utf8Char, &text[i], charLen);
        
        // 获取字符类型
        CharType type = getCharType(utf8Char);
        
        // 处理换行符
        if(type == CHAR_CONTROL && utf8Char[0] == 0x0A) {
            // 换行
            currentX = startX;
            if(lineHeight == 0) {
                // 使用最大字体计算行高
                const FontConfig* fontConfig = getFontConfig(FONT_32x32);
                lineHeight = fontConfig ? (int)(fontConfig->height * scale) + 2 : 34;
            }
            currentY += lineHeight;
            i += charLen;
            continue;
        }
        
        // 处理空格
        if(type == CHAR_CONTROL && utf8Char[0] == 0x20) {
            // 计算空格宽度
            int spaceWidth;
            const FontConfig* fontConfig = getFontConfig(FONT_ASCII_16x32);
            if(fontConfig) {
                spaceWidth = (int)(fontConfig->width * scale);
            } else {
                spaceWidth = (int)(8 * scale);  // 默认8像素
            }
            
            // 换行检查
            if(config.autoWrap && currentX + spaceWidth > 240) {
                currentX = startX;
                if(lineHeight == 0) {
                    const FontConfig* hzFontConfig = getFontConfig(FONT_32x32);
                    lineHeight = hzFontConfig ? (int)(hzFontConfig->height * scale) + 2 : 34;
                }
                currentY += lineHeight;
            } else {
                currentX += spaceWidth + config.spacing;
            }
            
            i += charLen;
            continue;
        }
        
        // 跳过其他控制字符
        if(type == CHAR_CONTROL) {
            i += charLen;
            continue;
        }
        
        // 根据字符类型获取基础字体大小
        const FontConfig* baseFont;
        if(type == CHAR_ASCII) {
            baseFont = getFontConfig(FONT_ASCII_16x32);
        } else {
            baseFont = getFontConfig(FONT_32x32);
        }
        
        if(!baseFont) {
            baseFont = getFontConfig(FONT_15x16);
        }
        
        // 计算放大后的尺寸
        int scaledWidth = (int)(baseFont->width * scale);
        int scaledHeight = (int)(baseFont->height * scale);
        
        // 更新行高
        if(scaledHeight > lineHeight) {
            lineHeight = scaledHeight;
        }
        
        // 换行检查
        if(config.autoWrap && currentX + scaledWidth + config.spacing > 240) {
            currentX = startX;
            currentY += lineHeight + 2;
            lineHeight = scaledHeight;  // 重置为新行的行高
        }
        
        // 显示放大字符
        displayCharScaled(currentX, currentY, utf8Char, color, bgColor, scale);
        
        // 移动到下一个位置
        currentX += scaledWidth + config.spacing;
        
        i += charLen;
    }
}

// 高级显示函数，智能选择最佳方案
void displayTextEnhanced(int x, int y, const char* text, uint16_t color, uint16_t bgColor, int size) {
    if(size <= 32) {
        // 使用原始字体
        if(size == 32) {
            setHanziFont(FONT_32x32);
            setAsciiFont(FONT_ASCII_16x32);
        } else if(size == 24) {
            setHanziFont(FONT_24x24);
            setAsciiFont(FONT_ASCII_12x24);
        } else if(size == 16) {
            setHanziFont(FONT_15x16);
            setAsciiFont(FONT_ASCII_8x16);
        } else {
            setHanziFont(FONT_11x12);
            setAsciiFont(FONT_ASCII_5x7);
        }
        displayText(x, y, text, color, bgColor);
    } else {
        // 计算放大倍数
        float scale = (float)size / 32.0f;
        displayTextScaled(x, y, text, color, bgColor, scale);
    }
}

void displayTextWithFormat(int x, int y, const char* text, uint16_t color, uint16_t bgColor, TextAlign align, bool autoWrap, int maxWidth) {
    // 保存原来的设置
    bool oldAutoWrap = config.autoWrap;
    TextAlign oldAlign = config.align;
    
    // 应用新设置
    config.autoWrap = autoWrap;
    config.align = align;
    
    // 根据对齐方式计算起始X坐标
    int startX = x;
    if(align == ALIGN_CENTER) {
        // 计算文本宽度
        int textWidth = calculateTextWidth(text);
        if(textWidth < maxWidth) {
            startX = x + (maxWidth - textWidth) / 2;
        }
    } else if(align == ALIGN_RIGHT) {
        int textWidth = calculateTextWidth(text);
        if(textWidth < maxWidth) {
            startX = x + maxWidth - textWidth;
        }
    }
    
    // 显示文本
    displayText(startX, y, text, color, bgColor);
    
    // 恢复原来的设置
    config.autoWrap = oldAutoWrap;
    config.align = oldAlign;
}

// 检查字符是否是ASCII（数字、字母、英文标点）
static bool isAsciiChar(const char* utf8Char) {
    if (strlen(utf8Char) == 1) {
        uint8_t c = utf8Char[0];
        // ASCII可打印字符
        return (c >= 32 && c <= 126);
    }
    return false;
}

// 仅显示汉字文本（跳过ASCII）
void displayChineseText(int x, int y, const char* text, uint16_t color, uint16_t bgColor) {
    int currentX = x;
    int currentY = y;
    
    int i = 0;
    while (text[i] != '\0') {
        // 提取UTF-8字符
        int charLen = getUtf8CharLength(text[i]);
        char utf8Char[5] = {0};
        strncpy(utf8Char, &text[i], charLen);
        
        // 只处理非ASCII字符（汉字和中文标点）
        if (!isAsciiChar(utf8Char)) {
            displayChar(currentX, currentY, utf8Char, color, bgColor);
            
            // 移动到下一个位置
            const FontConfig* fontConfig = getFontConfig(config.hanziFont);
            if (fontConfig) {
                currentX += fontConfig->width + config.spacing;
            }
        }
        
        i += charLen;
    }
}

// 混合显示：ASCII用TFT_eSPI内置字体，汉字用字库
void displayMixedText(int x, int y, const char* text, uint16_t color, uint16_t bgColor) {
    int currentX = x;
    int currentY = y;
    
    // 保存原来的字体设置
    FontType oldHanziFont = config.hanziFont;
    FontType oldAsciiFont = config.asciiFont;
    
    // 设置中文字体
    setHanziFont(FONT_15x16);
    
    int i = 0;
    while (text[i] != '\0') {
        // 提取UTF-8字符
        int charLen = getUtf8CharLength(text[i]);
        char utf8Char[5] = {0};
        strncpy(utf8Char, &text[i], charLen);
        
        if (isAsciiChar(utf8Char)) {
            // ASCII字符：使用TFT_eSPI内置字体（速度快）
            tft.setTextColor(color, bgColor);
            tft.setCursor(currentX, currentY);
            tft.print(utf8Char);
            
            // 移动到下一个位置（使用内置字体宽度）
            currentX += 8 + config.spacing;  // 假设8像素宽度
        } else {
            // 汉字或中文标点：使用字库芯片
            displayChar(currentX, currentY, utf8Char, color, bgColor);
            
            // 移动到下一个位置
            const FontConfig* fontConfig = getFontConfig(config.hanziFont);
            if (fontConfig) {
                currentX += fontConfig->width + config.spacing;
            }
        }
        
        i += charLen;
    }
    
    // 恢复字体设置
    config.hanziFont = oldHanziFont;
    config.asciiFont = oldAsciiFont;
}

#define PINYIN_TABLE_START   0x001F36F0   // 基地址（同时也是汉字列表基地址）
#define PINYIN_TABLE_END     0x001F7CC8   // 拼音表结束地址
#define PINYIN_ENTRY_START   0x001F3720   // 第一个拼音条目地址
#define PINYIN_ENTRY_SIZE    8             // 每个条目8字节

int findHanziByPinyin(const char* pinyin, uint16_t* outCodes, int maxCount) {
    if (!pinyin || !outCodes || maxCount <= 0) return 0;

    // 确保拼音为小写（调用者应传入小写，这里不做转换）
    
    uint8_t entry[PINYIN_ENTRY_SIZE];
    for (uint32_t addr = PINYIN_ENTRY_START; addr < PINYIN_TABLE_END; addr += PINYIN_ENTRY_SIZE) {
        // 读取一个条目
        readFontData(addr, entry, PINYIN_ENTRY_SIZE);

        // 解析前6字节为拼音字母（不足6的后面为0）
        char pinyinEntry[7] = {0};
        bool valid = true;
        for (int i = 0; i < 6; i++) {
            if (entry[i] != 0) {
                if (entry[i] >= 'a' && entry[i] <= 'z') {
                    pinyinEntry[i] = entry[i];
                } else {
                    valid = false;  // 非字母，说明不是拼音条目（可能是其他数据）
                    break;
                }
            }
        }
        if (!valid || pinyinEntry[0] == 0) continue;

        // 与目标拼音比较
        if (strcmp(pinyinEntry, pinyin) == 0) {
            // 读取偏移量（大端序）
            uint16_t offset = (entry[6] << 8) | entry[7];
            uint32_t listAddr = PINYIN_TABLE_START + offset;  // 汉字列表起始地址

            // 读取汉字列表直到遇到 0x0000 或缓冲区满
            int count = 0;
            while (count < maxCount) {
              uint8_t buf[2];
              readFontData(listAddr, buf, 2);
              uint16_t code = (buf[0] << 8) | buf[1];
              if (code == 0x0000) break;
              outCodes[count++] = code;
              listAddr += 2;
            }
            return count;
        }
    }
    return 0;  // 未找到该拼音
}
