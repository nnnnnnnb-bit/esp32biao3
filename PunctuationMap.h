// PunctuationMap.h - 修正版
#ifndef PUNCTUATION_MAP_H
#define PUNCTUATION_MAP_H

#include <Arduino.h>
#include <stdint.h>
#include <pgmspace.h>

// 标点符号映射结构（修正为与.cpp一致）
struct PunctuationMapEntry {
    const char* utf8;      // UTF-8字符串
    uint16_t gb2312;       // GB2312编码
};

extern const PunctuationMapEntry punctuationMap[];
extern const int punctuationMapSize;

uint16_t findPunctuationCode(const char* utf8);

#endif
