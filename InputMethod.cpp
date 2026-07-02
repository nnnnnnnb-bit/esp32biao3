#include "InputMethod.h"

static void handleKeyConfirm();

// 键盘布局（复用之前定义的数组，也可以在此处重新定义）
static const char keyboard[4][13] = {
    {'1','2','3','4','5','6','7','8','9','0','-','=','<'},
    {'q','w','e','r','t','y','u','i','o','p','[',']','\\'},
    {'a','s','d','f','g','h','j','k','l',';','\'',' ',' '},
    {'z','x','c','v','b','n','m',',','.','/',' ',' ',' '}
};
static const char keyboardUpper[4][13] = {
    {'!','@','#','$','%','^','&','*','(',')','_','+','<'},
    {'Q','W','E','R','T','Y','U','I','O','P','{','}','|'},
    {'A','S','D','F','G','H','J','K','L',':','"',' ',' '},
    {'Z','X','C','V','B','N','M','<','>','?',' ',' ',' '}
};

// 全局输入法状态
static IMState im;

// 构造函数
IMState::IMState() : active(false), needRedraw(false),
    kbCursorX(0), kbCursorY(0), shiftMode(false), capsLock(false),
    inputMode(0), pinyin(""), candidateCount(0), candidateIndex(0),
    candidateOffset(0), result(""), maxLength(0) {}

// ---------- 辅助函数 ----------
static bool isAlpha(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

static char getKeyChar(int col, int row) {
    if (row == 4) return ' ';
    if (im.shiftMode) {
        return keyboardUpper[row][col];
    } else {
        return keyboard[row][col];
    }
}

static void updatePinyinCandidates() {
    if (im.pinyin.length() == 0) {
        im.candidateCount = 0;
        return;
    }
    im.candidateCount = findHanziByPinyin(im.pinyin.c_str(), im.candidates, 20);
    if (im.candidateCount > 0) {
        im.candidateIndex = 0;
        im.candidateOffset = 0;
    }
}

static void insertHanziFromPinyin() {
    if (im.candidateCount > 0) {
        uint16_t code = im.candidates[im.candidateIndex];
        char hanzi[4];
        if (getHanziByCode(code, hanzi, sizeof(hanzi))) {
            im.result += hanzi;
        }
    }
    im.pinyin = "";
    im.candidateCount = 0;
}

// ---------- 绘制函数 ----------
static void drawKeyboardGrid() {
    const int keyWidth = 15;
    const int keyHeight = 20;
    const int startX = 10;
    const int startY = 90;
    const int keySpacing = 2;
    
    // 字母键
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 13; col++) {
            int x = startX + col * (keyWidth + keySpacing);
            int y = startY + row * (keyHeight + keySpacing);
            bool selected = (im.kbCursorY == row && im.kbCursorX == col);
            
            char ch = getKeyChar(col, row);
            uint16_t bgColor = selected ? TFT_BLUE : TFT_DARKGREY;
            
            tft.fillRect(x, y, keyWidth, keyHeight, bgColor);
            tft.drawRect(x, y, keyWidth, keyHeight, TFT_WHITE);
            
            if (ch != ' ') {
                String str = String(ch);
                if (ch == '<') str = "←";
                int textX = x + (keyWidth - str.length() * 6) / 2; // 6为字符近似宽度
                int textY = y + 5;
                displayText(textX, textY, str.c_str(), COLOR_WHITE, bgColor);
            }
        }
    }
    
    // 功能键行（宽度40）
    int funcY = startY + 4 * (keyHeight + keySpacing) + 5;
    int funcKeyWidths[4] = {40, 40, 40, 40};
    int funcX = startX;
    const char* funcLabels[4] = {"Shift", "Caps", (im.inputMode == 0) ? "中" : "英", "←"};
    
    for (int col = 0; col < 4; col++) {
        int x = funcX;
        int width = funcKeyWidths[col];
        bool selected = (im.kbCursorY == 4 && im.kbCursorX == col);
        uint16_t bgColor;
        if (selected) {
            bgColor = TFT_BLUE;
        } else {
            if (col == 0) bgColor = im.shiftMode ? TFT_GREEN : TFT_DARKGREY;
            else if (col == 1) bgColor = im.capsLock ? TFT_YELLOW : TFT_DARKGREY;
            else if (col == 2) bgColor = (im.inputMode == 1) ? TFT_GREEN : TFT_DARKGREY;
            else bgColor = TFT_DARKGREY;
        }
        
        tft.fillRect(x, funcY, width, keyHeight, bgColor);
        tft.drawRect(x, funcY, width, keyHeight, TFT_WHITE);
        
        int textX = x + (width - strlen(funcLabels[col]) * 6) / 2;
        int textY = funcY + 5;
        displayText(textX, textY, funcLabels[col], COLOR_WHITE, bgColor);
        
        funcX += width + keySpacing;
    }
}

// ---------- 公共接口 ----------
void imInit(String initialText, int maxLen) {
    im.result = initialText;
    im.maxLength = maxLen;
    im.active = false;
    im.needRedraw = false;
}

void imActivate() {
    im.active = true;
    im.needRedraw = true;
    im.kbCursorX = 0;
    im.kbCursorY = 0;
    im.shiftMode = false;
    im.capsLock = false;
    im.inputMode = 0;
    im.pinyin = "";
    im.candidateCount = 0;
}

void imDeactivate(bool confirm) {
    if (!confirm) {
        // 取消输入，不保存结果（但可保留原有result）
        // 这里可根据需求决定是否清空
    }
    im.active = false;
    im.needRedraw = true;
}

bool imIsActive() {
    return im.active;
}

String imGetResult() {
    return im.result;
}

bool imNeedRedraw() {
    bool ret = im.needRedraw;
    im.needRedraw = false;
    return ret;
}

void imDraw() {
    tft.startWrite();
    tft.fillScreen(TFT_BLACK);
    setHanziFont(FONT_15x16);      // 设置汉字字体（可根据需要选择）
    setAsciiFont(FONT_ASCII_8x16); // 设置ASCII字体
    
    // 显示当前已输入的内容
    displayText(10, 30, im.result.c_str(), COLOR_CYAN, COLOR_BLACK);
    
    // 拼音候选区域
    if (im.inputMode == 1 && im.pinyin.length() > 0) {
        displayText(10, 50, ("拼音:" + im.pinyin).c_str(), COLOR_YELLOW,  COLOR_BLACK);
        
        int startX = 10;
        int y = 70;
        for (int i = 0; i < 4; i++) {
            int idx = im.candidateOffset + i;
            if (idx >= im.candidateCount) break;
            uint16_t code = im.candidates[idx];
            char hanzi[4];
            if (getHanziByCode(code, hanzi, sizeof(hanzi))) {
                String text = hanzi;
                if (idx == im.candidateIndex) {
                    text = "[" + text + "]";
                }
                displayText(startX + i * 40, y, text.c_str(), COLOR_WHITE, COLOR_BLACK);
            }
        }
    }
    
    // 绘制键盘
    drawKeyboardGrid();
    
    tft.endWrite();
}

// ---------- 按键处理 ----------
void imHandleButton(int btn, bool longPress) {
    if (!im.active) return;
    
    // 长按处理（拼音模式下候选操作）
    if (longPress) {
        if (im.inputMode == 1 && im.candidateCount > 0) {
            switch (btn) {
                case 0: // 上长按：上一页
                    im.candidateOffset = max(0, im.candidateOffset - 4);
                    im.needRedraw = true;
                    break;
                case 1: // 下长按：下一页
                    if (im.candidateOffset + 4 < im.candidateCount) {
                        im.candidateOffset += 4;
                    }
                    im.needRedraw = true;
                    break;
                case 2: // 左长按：上一个候选
                    if (im.candidateIndex > 0) {
                        im.candidateIndex--;
                        if (im.candidateIndex < im.candidateOffset) {
                            im.candidateOffset = im.candidateIndex;
                        }
                    }
                    im.needRedraw = true;
                    break;
                case 3: // 右长按：下一个候选
                    if (im.candidateIndex < im.candidateCount - 1) {
                        im.candidateIndex++;
                        if (im.candidateIndex >= im.candidateOffset + 4) {
                            im.candidateOffset = im.candidateIndex - 3;
                        }
                    }
                    im.needRedraw = true;
                    break;
                case 4: // 确定长按：插入当前选中汉字
                    insertHanziFromPinyin();
                    im.needRedraw = true;
                    break;
            }
        }
        return;
    }
    
    // 短按处理（键盘光标移动和功能键）
    switch (btn) {
        case 0: // 上
            im.kbCursorY--;
            if (im.kbCursorY < 0) im.kbCursorY = 4;
            im.needRedraw = true;
            break;
        case 1: // 下
            im.kbCursorY++;
            if (im.kbCursorY > 4) im.kbCursorY = 0;
            im.needRedraw = true;
            break;
        case 2: // 左
            im.kbCursorX--;
            if (im.kbCursorY == 4) {
                if (im.kbCursorX < 0) im.kbCursorX = 3;
            } else {
                if (im.kbCursorX < 0) im.kbCursorX = 12;
            }
            im.needRedraw = true;
            break;
        case 3: // 右
            im.kbCursorX++;
            if (im.kbCursorY == 4) {
                if (im.kbCursorX > 3) im.kbCursorX = 0;
            } else {
                if (im.kbCursorX > 12) im.kbCursorX = 0;
            }
            im.needRedraw = true;
            break;
        case 4: // 确定键
            handleKeyConfirm();  // 单独处理确定键
            break;
        case 5: // 取消键
            imDeactivate(false); // 取消输入
            im.needRedraw = true;
            break;
    }
    
    // 自动关闭Shift（除非CapsLock）
    if (!im.capsLock && btn != 4) {
        im.shiftMode = false;
        im.needRedraw = true;
    }
}

// 确定键处理（内部函数）
static void handleKeyConfirm() {
    if (im.kbCursorY == 4) {
        // 功能键
        switch (im.kbCursorX) {
            case 0: // Shift
                im.shiftMode = !im.shiftMode;
                im.needRedraw = true;
                break;
            case 1: // Caps
                im.capsLock = !im.capsLock;
                im.shiftMode = im.capsLock;
                im.needRedraw = true;
                break;
            case 2: // 中/英切换
                im.inputMode = (im.inputMode == 0) ? 1 : 0;
                im.pinyin = "";
                im.candidateCount = 0;
                im.needRedraw = true;
                break;
            case 3: // 退格
                if (im.inputMode == 1 && im.pinyin.length() > 0) {
                    im.pinyin.remove(im.pinyin.length() - 1);
                    updatePinyinCandidates();
                } else if (im.result.length() > 0) {
                    // 删除最后一个字符（需处理UTF-8）
                    int len = 1;
                    char last = im.result[im.result.length()-1];
                    if ((last & 0x80) == 0) len = 1;
                    else if ((last & 0xE0) == 0xC0) len = 2;
                    else if ((last & 0xF0) == 0xE0) len = 3;
                    im.result.remove(im.result.length() - len, len);
                }
                im.needRedraw = true;
                break;
        }
    } else {
        // 字母键
        char key = getKeyChar(im.kbCursorX, im.kbCursorY);
        if (key == '<') {
            // 退格键
            if (im.inputMode == 1 && im.pinyin.length() > 0) {
                im.pinyin.remove(im.pinyin.length() - 1);
                updatePinyinCandidates();
            } else if (im.result.length() > 0) {
                int len = 1;
                char last = im.result[im.result.length()-1];
                if ((last & 0x80) == 0) len = 1;
                else if ((last & 0xE0) == 0xC0) len = 2;
                else if ((last & 0xF0) == 0xE0) len = 3;
                im.result.remove(im.result.length() - len, len);
            }
            im.needRedraw = true;
        } else if (key != ' ') {
            if (im.inputMode == 0) {
                // 英文模式：直接插入
                if (im.maxLength == 0 || im.result.length() < im.maxLength) {
                    im.result += key;
                }
            } else {
                // 拼音模式
                if (isAlpha(key)) {
                    im.pinyin += key;
                    updatePinyinCandidates();
                } else {
                    // 非字母（数字、标点）直接插入
                    if (im.maxLength == 0 || im.result.length() < im.maxLength) {
                        im.result += key;
                    }
                }
            }
            im.needRedraw = true;
        }
    }
}
