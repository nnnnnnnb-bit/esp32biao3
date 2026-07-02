#include "FileManager.h"

// ---------- 初始化 ----------
void FileManager::begin(int screenWidth, int screenHeight) {
  _width = screenWidth;
  _height = screenHeight;
  _maxRows = (_height - 40) / _rowHeight;  // 40为顶部路径和分割线占用高度
  if (_maxRows < 1) _maxRows = 1;
  _enterDirectory("/");
  _fmMode = FM_BROWSE;
  _menuSelected = 0;
}

// ---------- 扫描目录 ----------
void FileManager::_scanDirectory(String path) {
  Serial.println("===== FM: _scanDirectory =====");
  Serial.print("原始路径: ");
  Serial.println(path);

  // 用于打开目录的路径：去掉末尾斜杠（根目录"/"除外）
  String openPath = path;
  if (openPath != "/" && openPath.endsWith("/")) {
    openPath = openPath.substring(0, openPath.length() - 1);
  }
  Serial.print("用于打开的路径: ");
  Serial.println(openPath);

  // 用于拼接完整路径的基路径：确保以斜杠结尾
  String basePath = path;
  if (!basePath.endsWith("/") && basePath != "/") {
    basePath += "/";
  }
  Serial.print("用于拼接的基路径: ");
  Serial.println(basePath);

  _entryCount = 0;

  File dir = SD.open(openPath);
  if (!dir) {
    Serial.println("❌ 无法打开目录");
    return;
  }
  if (!dir.isDirectory()) {
    Serial.println("❌ 路径不是目录");
    dir.close();
    return;
  }

  while (File entry = dir.openNextFile()) {
    String fileName = String(entry.name());
    Serial.print("发现: ");
    Serial.println(fileName);

    if (fileName == "." || fileName == "..") {
      entry.close();
      continue;
    }

    if (_entryCount >= 100) break;

    // 拼接完整路径
    String fullPath = basePath + fileName;
    fullPath.replace("//", "/");

    _entries[_entryCount].name = fileName;
    _entries[_entryCount].fullPath = fullPath;
    _entries[_entryCount].isDirectory = entry.isDirectory();
    _entries[_entryCount].size = entry.size();
    _entryCount++;

    entry.close();
  }
  dir.close();

  Serial.print("扫描完成，共 ");
  Serial.print(_entryCount);
  Serial.println(" 个条目");
  _sortEntries();
}

// ---------- 排序（目录在前，名称字母升序）----------
void FileManager::_sortEntries() {
  // 冒泡排序（简单稳定）
  for (int i = 0; i < _entryCount - 1; i++) {
    for (int j = i + 1; j < _entryCount; j++) {
      bool swapNeeded = false;
      if (_entries[i].isDirectory != _entries[j].isDirectory) {
        // 目录在前
        swapNeeded = _entries[j].isDirectory;
      } else {
        // 同类型按名称比较（不区分大小写）
        swapNeeded = _entries[i].name.compareTo(_entries[j].name) > 0;
      }
      if (swapNeeded) {
        FM_FileEntry tmp = _entries[i];
        _entries[i] = _entries[j];
        _entries[j] = tmp;
      }
    }
  }
}

// ---------- 格式化文件大小 ----------
String FileManager::_formatSize(size_t bytes) {
  char buf[20];
  if (bytes < 1024) {
    sprintf(buf, "%dB", (int)bytes);
  } else if (bytes < 1024 * 1024) {
    sprintf(buf, "%.1fKB", bytes / 1024.0);
  } else {
    sprintf(buf, "%.1fMB", bytes / (1024.0 * 1024.0));
  }
  return String(buf);
}

// ---------- 进入目录 ----------
void FileManager::_enterDirectory(String path) {
  Serial.println("=== _enterDirectory ===");
  Serial.print("传入路径: ");
  Serial.println(path);

  if (path == "") path = "/";

  File dir = SD.open(path);
  if (!dir) {
    Serial.println("❌ 无法打开目录");
    return;
  }
  if (!dir.isDirectory()) {
    Serial.println("❌ 不是目录");
    dir.close();
    return;
  }
  dir.close();

  _currentPath = path;           // 保存原始路径（用于显示）
  _scanDirectory(path);          // 扫描（内部会规范化）
  _selectedIndex = 0;
  _scrollOffset = 0;

  _drawStatic();
  _drawList();
}

// ---------- 返回上级 ----------
void FileManager::_goToParent() {
  if (_currentPath == "/") return;
  
  // 获取父路径
  String parent = _currentPath;
  if (parent.endsWith("/")) parent.remove(parent.length() - 1);
  int lastSlash = parent.lastIndexOf('/');
  if (lastSlash == 0) parent = "/";
  else parent = parent.substring(0, lastSlash);
  
  _enterDirectory(parent);
}

// ---------- 更新滚动偏移 ----------
void FileManager::_updateScroll() {
  if (_selectedIndex < _scrollOffset) {
    _scrollOffset = _selectedIndex;
  } else if (_selectedIndex >= _scrollOffset + _maxRows) {
    _scrollOffset = _selectedIndex - _maxRows + 1;
  }
  // 边界保护
  if (_scrollOffset < 0) _scrollOffset = 0;
  if (_scrollOffset > _entryCount - _maxRows) _scrollOffset = max(0, _entryCount - _maxRows);
}

void FileManager::_drawStatic() {
  tft.startWrite();
  // 设置字体（仅影响后续文本绘制）
  setHanziFont(FONT_15x16);
  setAsciiFont(FONT_ASCII_8x16);
  setTextColor(COLOR_WHITE, COLOR_BLACK);
  
  // 清空屏幕顶部区域（0~25 像素）
  tft.fillRect(0, 0, _width, 25, TFT_BLACK);
  
  // 路径
  String displayPath = "SD:" + _currentPath;
  if (displayPath.length() > 26) {
    displayPath = "..." + displayPath.substring(displayPath.length() - 23);
  }
  displayText(0, 0, displayPath.c_str(), COLOR_CYAN, COLOR_BLACK);
  
  // 分割线（直接用 tft 画线更快）
  tft.drawFastHLine(0, 16, _width, TFT_DARKGREY);
  tft.endWrite();
}

// 只重绘文件列表区域（y=26 以下）
void FileManager::_drawList() {
  tft.startWrite();
  
  // 1. 清空整个列表区域（避免残留）
  tft.fillRect(0, 26, _width, _height - 26, TFT_BLACK);
  
  // 2. 绘制当前可见条目
  _updateScroll();
  int endIdx = min(_scrollOffset + _maxRows, _entryCount);
  for (int i = _scrollOffset; i < endIdx; i++) {
    int y = 26 + (i - _scrollOffset) * _rowHeight;
    
    // 选中箭头
    if (i == _selectedIndex) {
      displayText(2, y, ">", COLOR_YELLOW, COLOR_BLACK);
    }
    
    // 目录/文件标识
    String prefix = _entries[i].isDirectory ? "[D]" : "[F]";
    displayText(20, y, prefix.c_str(),
                _entries[i].isDirectory ? COLOR_GREEN : COLOR_BLUE, COLOR_BLACK);
    
    // 文件名（截断）
    String displayName = _entries[i].name;
    int maxNameLen = _entries[i].isDirectory ? 20 : 18;
    if (displayName.length() > maxNameLen) {
      displayName = displayName.substring(0, maxNameLen - 3) + "...";
    }
    displayText(70, y, displayName.c_str(), COLOR_WHITE, COLOR_BLACK);
    
    // 文件大小
    if (!_entries[i].isDirectory) {
      String sizeStr = _formatSize(_entries[i].size);
      displayText(200, y, sizeStr.c_str(), COLOR_ORANGE, COLOR_BLACK);
    }
  }
  
  // 3. 底部滚动提示（只更新提示区域）
  tft.fillRect(0, _height - 20, _width, 20, TFT_BLACK); // 清空底部条
  if (_entryCount > _maxRows) {
    char scrollInfo[20];
    sprintf(scrollInfo, "%d/%d", _selectedIndex + 1, _entryCount);
    displayText(180, _height - 18, scrollInfo, COLOR_GRAY, COLOR_BLACK);
    if (_scrollOffset > 0) displayText(2, _height - 18, "▲", COLOR_GRAY, COLOR_BLACK);
    if (_scrollOffset + _maxRows < _entryCount) displayText(220, _height - 18, "▼", COLOR_GRAY, COLOR_BLACK);
  }
  
  tft.endWrite();
}

// ---------- 绘制界面 ----------
void FileManager::draw() {
    if (!_active) return;
    
    // 如果输入法激活，由输入法绘制
    if (imIsActive()) {
        if (imNeedRedraw()) imDraw();
        return;
    }
    
    tft.startWrite();
    clearScreen(COLOR_BLACK);
    _drawStatic();      // 绘制路径等
    
    if (_fmMode == FM_BROWSE) {
        _drawList();
    } else if (_fmMode == FM_MENU) {
        _drawList();    // 先绘制列表
        _drawMenu();    // 再叠加菜单
    }
    tft.endWrite();
}

void FileManager::_deleteCurrent() {
    String path = _entries[_selectedIndex].fullPath;
    bool success = false;
    
    if (_entries[_selectedIndex].isDirectory) {
        // 删除空文件夹（如需递归删除需额外实现）
        success = SD.rmdir(path);
    } else {
        success = SD.remove(path);
    }
    
    if (success) {
        Serial.println("删除成功");
    } else {
        Serial.println("删除失败");
    }
    
    // 重新扫描当前目录
    _scanDirectory(_currentPath);
    if (_selectedIndex >= _entryCount) _selectedIndex = _entryCount - 1;
    _fmMode = FM_BROWSE;
    draw();
}

void FileManager::_startRename() {
    _pendingPath = _entries[_selectedIndex].fullPath;
    String oldName = _entries[_selectedIndex].name;
    
    imInit(oldName, 0);      // 预设旧名称
    imActivate();
    _fmMode = FM_RENAME;
    draw();                  // 触发输入法绘制
}

void FileManager::_startNewFolder() {
    _pendingPath = _currentPath;   // 在当前目录下创建
    imInit("新建文件夹", 0);
    imActivate();
    _fmMode = FM_NEWFOLDER;
    draw();
}

void FileManager::_renameFile(String oldPath, String newName) {
    String newPath = _currentPath + "/" + newName;
    newPath.replace("//", "/");
    
    if (SD.rename(oldPath, newPath)) {
        Serial.println("重命名成功");
    } else {
        Serial.println("重命名失败");
    }
    // 刷新列表
    _scanDirectory(_currentPath);
}

void FileManager::_createFolder(String parentPath, String folderName) {
    String newPath = parentPath + "/" + folderName;
    newPath.replace("//", "/");
    
    if (SD.mkdir(newPath)) {
        Serial.println("文件夹创建成功");
    } else {
        Serial.println("文件夹创建失败");
    }
    _scanDirectory(_currentPath);
}

// ---------- 按键处理 ----------
bool FileManager::handleKeyUp(bool longPress) {
    if (!_active) return false;
    
    if (imIsActive()) {
        imHandleButton(0, longPress);
        imDraw();   // 强制刷新输入法界面
        return true;
    }
    
    switch (_fmMode) {
        case FM_BROWSE:
            // 原有滚动逻辑
            if (longPress) {
                _selectedIndex = 0;
                _scrollOffset = 0;
            } else {
                if (_selectedIndex > 0) {
                  _selectedIndex--;
                } else {
                  _selectedIndex = _entryCount - 1;
                }
            }
            draw();
            break;
        case FM_MENU:
            if (!longPress) {
                _menuSelected = (_menuSelected - 1 + 4) % 4;
                draw();
            }
            break;
        default:
            break;
    }
    return true;
}

bool FileManager::handleKeyDown(bool longPress) {
    if (!_active) return false;
    
    if (imIsActive()) {
        imHandleButton(1, longPress);
        imDraw();   // 强制刷新输入法界面
        return true;
    }
    
    switch (_fmMode) {
        case FM_BROWSE:
            if (longPress) {
                _selectedIndex = _entryCount - 1;
                _scrollOffset = max(0, _entryCount - _maxRows);
            } else {
                if (_selectedIndex < _entryCount - 1) {
                  _selectedIndex++;
                } else {
                  _selectedIndex = 0;
                }
            }
            draw();
            break;
        case FM_MENU:
            if (!longPress) {
                _menuSelected = (_menuSelected + 1) % 4;
                draw();
            }
            break;
        default:
            break;
    }
    return true;
}

bool FileManager::handleKeyLeft(bool longPress) {
    if (!_active) return false;
    if (imIsActive()) {
        imHandleButton(2, longPress);
        imDraw();   // 强制刷新输入法界面
        return true;
    }
    // 左键在浏览模式可留作排序等扩展
    return false;
}


bool FileManager::handleKeyRight(bool longPress) {
    if (!_active) return false;
    if (imIsActive()) {
        imHandleButton(3, longPress);
        imDraw();   // 强制刷新输入法界面
        return true;
    }
    return false;
}

bool FileManager::handleKeyConfirm(bool longPress) {
    if (!_active) return false;
    
    // 输入法激活时转发
    if (imIsActive()) {
        imHandleButton(4, longPress);
        // 检查输入是否结束
        if (!imIsActive()) {
            // 获取输入结果并执行对应操作
            String result = imGetResult();
            if (_fmMode == FM_RENAME) {
                _renameFile(_pendingPath, result);
            } else if (_fmMode == FM_NEWFOLDER) {
                _createFolder(_pendingPath, result);
            }
            _fmMode = FM_BROWSE;
            draw();
        }
        imDraw();   // 强制刷新输入法界面
        return true;
    }
    
    switch (_fmMode) {
        case FM_BROWSE:
            if (longPress) {
              // 长按进入菜单
              _fmMode = FM_MENU;
              _menuSelected = 0;
              draw();
            } else {
              // 短按原有逻辑（进入目录或打开文件）
              if (_entryCount == 0) return true;
              if (_entries[_selectedIndex].isDirectory) {
                _enterDirectory(_entries[_selectedIndex].fullPath);
                draw();
              } else {
                if (onFileOpen) onFileOpen(_entries[_selectedIndex].fullPath);
              }
            }
            break;
        case FM_MENU:
            if (!longPress) {
                switch (_menuSelected) {
                    case 0: _deleteCurrent(); break;
                    case 1: _startRename(); break;
                    case 2: _startNewFolder(); break;
                    case 3: _fmMode = FM_BROWSE; draw(); break;
                }
            }
            break;
        default:
            break;
    }
    return true;
}

bool FileManager::handleKeyBack(bool longPress) {
    if (!_active) return false;
    
    if (imIsActive()) {
        if (longPress) {
            // 长按取消：保存并退出输入法
            imDeactivate(true);
            if (!imIsActive()) {
                String result = imGetResult();
                if (_fmMode == FM_RENAME) {
                    _renameFile(_pendingPath, result);
                } else if (_fmMode == FM_NEWFOLDER) {
                    _createFolder(_pendingPath, result);
                }
                _fmMode = FM_BROWSE;
                draw();
            }
        } else {
            // 短按取消：放弃输入
            imDeactivate(false);
            _fmMode = FM_BROWSE;
            draw();
            imDraw();   // 强制刷新输入法界面
        }
        return true;
    }
    
    // 原有非输入法状态的处理...
    switch (_fmMode) {
        case FM_BROWSE:
            if (longPress) {
                _active = false;  // 隐藏文件管理器
            } else {
                _goToParent();
                draw();
            }
            break;
        case FM_MENU:
            _fmMode = FM_BROWSE;
            draw();
            break;
        default:
            break;
    }
    return true;
}

void FileManager::_drawMenu() {
    // 菜单背景
    tft.fillRect(60, 80, 120, 100, TFT_BLACK);
    tft.drawRect(60, 80, 120, 100, TFT_WHITE);
    const char* items[] = {"删除", "重命名", "新建文件夹", "取消"};
    for (int i = 0; i < 4; i++) {
        int y = 90 + i * 20;
        if (i == _menuSelected) {
            displayText(70, y, ">", COLOR_YELLOW, COLOR_BLACK);
            displayText(85, y, items[i], COLOR_YELLOW, COLOR_BLACK);
        } else {
            displayText(85, y, items[i], COLOR_WHITE, COLOR_BLACK);
        }
    }
}
