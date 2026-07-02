// HanziMap.h - 简化版（只包含汉字）
#ifndef HANZI_MAP_H
#define HANZI_MAP_H

#include <Arduino.h>
#include <stdint.h>
#include <pgmspace.h>

// 汉字映射结构
struct HanziMapEntry {
    const char* utf8;      // UTF-8字符串
    uint16_t gb2312;       // GB2312编码
};

// 汉字映射表
extern const HanziMapEntry hanziMap[];
extern const int hanziMapSize;

// 查找汉字编码
uint16_t findHanziCode(const char* utf8);

//通过汉字编码找汉字
bool getHanziByCode(uint16_t gb2312Code, char* buffer, size_t bufferSize);

#endif
