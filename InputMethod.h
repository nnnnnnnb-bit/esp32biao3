#ifndef INPUTMETHOD_H
#define INPUTMETHOD_H

#include "ChineseDisplay.h"

// 输入法状态结构体
struct IMState {
    // 状态标志
    bool active;                // 输入法是否激活
    bool needRedraw;            // 是否需要重绘
    
    // 键盘光标
    int kbCursorX, kbCursorY;   // 0-12, 0-4
    bool shiftMode;
    bool capsLock;
    
    // 输入法模式
    int inputMode;               // 0:英文，1:拼音
    String pinyin;               // 当前拼音串
    uint16_t candidates[20];      // 候选汉字GB2312编码
    int candidateCount;           // 候选数量
    int candidateIndex;           // 当前选中的候选索引
    int candidateOffset;          // 候选显示偏移
    
    // 输入结果
    String result;                // 用户最终输入的字符串（初始可预设）
    int maxLength;                // 最大字符数（0表示无限制）
    
    // 构造函数
    IMState();
};

// 公共接口
void imInit(String initialText = "", int maxLen = 0);
void imActivate();
void imDeactivate(bool confirm);  // confirm=true:保存结果，false:取消
bool imIsActive();
String imGetResult();
void imHandleButton(int btn, bool longPress);
void imDraw();
bool imNeedRedraw();

#endif
