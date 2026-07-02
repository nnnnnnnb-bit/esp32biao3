#ifndef FILE_MANAGER_H
#define FILE_MANAGER_H

#include <Arduino.h>
#include <SD.h>
#include "ChineseDisplay.h"   // 你的显示库
#include "InputMethod.h"

// 文件条目结构（独立命名，避免冲突）
struct FM_FileEntry {
  String name;
  String fullPath;
  bool isDirectory;
  size_t size;
};

// 文件管理器模式
enum FMMode {
    FM_BROWSE,      // 浏览模式
    FM_MENU,        // 菜单模式
    FM_RENAME,      // 重命名（输入法激活）
    FM_NEWFOLDER    // 新建文件夹（输入法激活）
};

// 文件管理器主类
class FileManager {
public:
  // 初始化：传入屏幕尺寸（默认240x240)
  void begin(int screenWidth = 240, int screenHeight = 240);
  
  // 主绘制函数（应在需要刷新屏幕时调用）
  void draw();
  
  // ---------- 按键事件处理（由你的按键扫描代码调用）----------
  // 返回值：true 表示事件已被处理，false 表示无需处理（可继续传递给其他模块）
  bool handleKeyUp(bool longPress = false);
  bool handleKeyDown(bool longPress = false);
  bool handleKeyLeft(bool longPress = false);
  bool handleKeyRight(bool longPress = false);
  bool handleKeyConfirm(bool longPress = false);
  bool handleKeyBack(bool longPress = false);
  
  // ---------- 状态查询 ----------
  bool isActive() { return _active; }           // 文件管理器是否处于激活状态
  void setActive(bool active) { _active = active; draw(); }  // 激活/隐藏
  
  // ---------- 自定义文件打开回调（你需要实现它）----------
  // 当用户选中一个非目录文件时，会调用此函数
  void (*onFileOpen)(String path) = nullptr;
  
private:
  // 内部函数
  void _scanDirectory(String path);
  void _enterDirectory(String path);
  void _goToParent();
  void _sortEntries();                 // 排序：文件夹在前，按名称字母顺序
  void _updateScroll();               // 根据选中项调整滚动偏移
  String _formatSize(size_t bytes);
  void _drawStatic();
  void _drawList();
  
  void _drawMenu();               // 绘制操作菜单
  void _deleteCurrent();          // 删除当前选中项
  void _startRename();            // 开始重命名（激活输入法）
  void _startNewFolder();         // 开始新建文件夹（激活输入法）
  void _renameFile(String oldPath, String newName);   // 执行重命名
  void _createFolder(String parentPath, String folderName); // 执行新建文件夹
  
  // 显示区域参数
  int _width;
  int _height;
  int _rowHeight = 20;                // 行高（像素）
  int _maxRows = 6;                  // 最大显示行数（240/20≈12，但需预留标题栏，取6舒适）
  
  // 状态变量
  bool _active = true;               // 是否显示文件管理器界面
  String _currentPath = "/";
  FM_FileEntry _entries[100];        // 文件条目数组
  int _entryCount = 0;
  int _selectedIndex = 0;
  int _scrollOffset = 0;

  FMMode _fmMode;
  int _menuSelected;              // 菜单选中索引
  String _pendingPath;            // 待操作路径（用于重命名/新建）
};

#endif
