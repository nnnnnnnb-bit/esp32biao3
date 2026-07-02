// IconDisplay.h
#ifndef ICON_DISPLAY_H
#define ICON_DISPLAY_H

#include <stdint.h>
#include <Arduino.h>

// 图标尺寸定义
typedef enum {
    ICON_SIZE_16 = 16,
    ICON_SIZE_24 = 24,
    ICON_SIZE_32 = 32
} IconSize;

// 预定义图标类型
typedef enum {
    ICON_WIFI,
    ICON_WIFI_LOCK,
    ICON_ACCESS,
    ICON_ACCESS_OFF,
    ICON_SETTING,
    ICON_JISUANQI,
    ICON_MINE,
    ICON_BOOK,
    ICON_MUSIC,
    ICON_FILEMANNER,
    ICON_PICTURE,
    ICON_FLAG,
    ICON_TRUE,
    ICON_EXIT,
    ICON_ALARM,
    ICON_WRONG,
    ICON_CODE,
    ICON_FUNCTION,
    ICON_BACKSPACE,
    ICON_BLUETOOTH,
    ICON_BLUETOOTH_OFF,
    ICON_LIGHT,
    ICON_PEN,
    ICON_TIAOSEBAN,
    ICON_TABLE,
    ICON_PYTHON,
} IconType;

// 初始化函数（可选）
void initIconDisplay();

// 显示XBM图标函数
void displayIcon(int x, int y, const uint8_t* bitmap, int width, int height, uint16_t color, uint16_t bgColor, bool drawBackground = true);

// 显示预定义图标函数
void drawIcon(int x, int y, IconType icon, uint16_t color, uint16_t bgColor = 0xFFFF, bool drawBackground = false);

// 绘制图标（无背景，透明）
void drawIconTransparent(int x, int y, IconType icon, uint16_t color);

// 获取图标尺寸
int getIconWidth(IconType icon);
int getIconHeight(IconType icon);

// 高级功能：缩放图标
void drawIconScaled(int x, int y, IconType icon, float scale, uint16_t color, uint16_t bgColor = 0xFFFF);

// 创建自定义图标
void drawCustomIcon(int x, int y, const uint8_t* bitmap, int width, int height, uint16_t color, uint16_t bgColor = 0xFFFF);

// 图标集合显示
void drawIconGrid(int startX, int startY, IconType icons[], int count, 
                 uint16_t color, uint16_t bgColor = 0xFFFF, int spacing = 5);

#endif // ICON_DISPLAY_H
