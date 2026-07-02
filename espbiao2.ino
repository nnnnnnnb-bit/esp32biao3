//百尺竿头，更进一步
//天下代码一大抄，看你会抄不会抄 ——by Seaflower
//坚持科技是第一生产力，人才是第一资源，创新是第一动力，坚持科教兴国战略，人才强国战略，创新驱动发展战略，坚持教育优先发展，科技自立自强，人才引领驱动，加快建设教育强国，科技强国，人才强国
#include "ChineseDisplay.h"              // 这个是关于字库芯片的库
#include <TimeLib.h>                     // 这个是NTP同步时间的库
#include <WiFi.h>                        // 这个是Wifi库
#include "FS.h"
#include "SPIFFS.h"                      // 这两个是关于SPIFFS的库
#include <SD.h>                          // 添加SD卡库
#include <SPI.h>                         // 添加SPI库
#include "IconDisplay.h"                 //显示图标的库
#include <math.h>
#include "tinyexpr.h"                    //解析数学表达式的库
#include "Audio.h"                       //这是音频播放相关的库
#include "FileManager.h"
#include <TJpg_Decoder.h>
#include "InputMethod.h"
#define LUA_32BITS
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
#include <WebServer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <atomic>
#include <freertos/semphr.h>
#include <sys/time.h>
#include <base64.h>
#include <ArduinoJson.h>

// ==================引脚定义=================
// 按键引脚
#define UP     32                      // 上
#define DOWN   33                      // 下
#define LEFT   34                      // 左
#define RIGHT  35                      // 右
#define OK     36                      // 确定
#define CANCEL 16                      // 取消（只输入，无中断）
#define JIAOYAN 39

// SD卡引脚
#define SD_MISO 19
#define SD_MOSI 23                     // 与TFT共享
#define SD_SCK  18                     // 与TFT共享
#define SD_CS   5                     // 单独的sd卡片选

// 音频引脚
#define I2S_BCK  25
#define I2S_WS   26
#define I2S_DOUT 27                    // 音频输出引脚

// 其他引脚
#define BeiGuang 17                    // 背光控制引脚

// ==================定义变量================
volatile int MiaoXiuZheng = 0;            // 秒钟修正
volatile int FenXiuZheng = 0;             // 分钟修正
volatile int ShiXiuZheng = 0;             // 小时修正
volatile int nian = 2026;                 // 年（初始化）
volatile int yue = 1;                    // 月（初始化）
volatile int ri = 17;                     // 天（初始化）
volatile int ShangYiCiXianShiShiJian = 0; // 上一次显示时间的时间
volatile int xingqi = 1;                 // 星期（初始化）

// NTP相关变量
int8_t timeZone = 8;                     // 时区
const char* ntpServer = "ntp1.aliyun.com"; // NTP服务器
bool ShiFouLianJieWiFi = false;          // 是否连接WiFi

// 记录上次显示的时间，用于局部刷新
int lastHours = -1, lastMinutes = -1, lastSeconds = -1;
String lastDateStr = "";
int lastWifiStatus = 0;                  //定义wifi状态，0表示不知道，1表示连接，-1表示没连接
bool ShiFouXianShiMiao = true;           //定义在时钟页面中是否显示秒钟

int ShiJianWeiZhiX = 20;
int ShiJianWeiZhiY = 50;                 //定义时间显示的位置的横纵坐标

int MiaoWeiZhiX = 200;
int MiaoWeiZhiY = 50;                    //定义显示秒钟位置的横纵坐标

const int monthDays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31}; // 月份天数表（非闰年）

bool buttonPressed[6] = {false, false, false, false, false, false};                  //一个数组用来定义按钮被按下了吗，0-5分别是上，下，左，右，确定，取消
bool buttonPressedLong[6] = {false, false, false, false, false, false};              //一个数组用来定义按钮是否是长按
int AnNiuAnXiaDeShiJian[6] = {0, 0, 0, 0, 0, 0};                                     //一个数组用来记录按钮是什么时候被按下的，顺序同上，下面也是
int AnNiuSongKaiDeShiJian[6] = {0, 0, 0, 0, 0, 0};                                   //一个数组用来记录按钮什么时候被松开的，防抖和判断长按短按用
bool AnNiuZhuangTai[6] = {false, false, false, false, false, false};                 //用来记录按钮状态，false表示没按，true表示按下

int LiangDu = 200;                                                                   //用来改变屏幕的亮度，由PWM调制实现

const int toolNumber = 11;                                                            //一共有几个工具
int mode = 0;                                                                        //用来管理模式，0表示时钟，1表示主界面
int tool = 0;                                                                        //用来管理主界面里应该显示那个东西，0表示显示wifi功能，1表示显示设置功能
String toolName[toolNumber] = {"WiFi", "设置", "计算器", "扫雷", "电子书", "音乐", "文件管理", "图片查看器", "运行脚本", "课程表", "运行长脚本"};//用来存储工具名

// =============================================================== WiFi相关变量 ===========================================================================================================
// WiFi扫描相关
int wifiMode = 0;                  // 0:WiFi列表, 1:密码输入, 2:连接中
int selectedWifiIndex = 0;         // 当前选中的WiFi索引
int wifiScrollOffset = 0;          // WiFi列表滚动偏移
int wifiCount = 0;                 // 扫描到的WiFi数量
String wifiNames[20];              // 存储WiFi名称
int wifiRssi[20];                  // 存储WiFi信号强度
bool wifiEncrypted[20];            // WiFi是否加密

// 键盘输入相关
String inputPassword = "";         // 输入的密码
int cursorX = 0;                   // 键盘光标X位置
int cursorY = 0;                   // 键盘光标Y位置
bool showPassword = false;         // 是否显示密码（明文）
String currentSsid = "";           // 当前正在连接的WiFi名称

// 键盘布局
const char keyboard[4][13] = {
  {'1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '<'},
  {'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\\'},
  {'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', ' ', ' '},
  {'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', ' ', ' ', ' '}
};

const char keyboardUpper[4][13] = {
  {'!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '<'},
  {'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '|'},
  {'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '\"', ' ', ' '},
  {'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', ' ', ' ', ' '}
};

bool shiftMode = false;            // 是否大写/符号模式
bool capsLock = false;             // 是否大写锁定

// ========================================================================= 设置功能相关变量 ==============================================================================================
int settingMode = 0;  // 0:设置主菜单, 1:亮度设置, 2:时间设置, 3:音量设置, 4:显示设置, 5:新旧时钟切换, 6:WiFi设置, 7:系统信息, 8:恢复默认, 9:校验设置 10:主题色设置
int settingIndex = 0; // 当前选中的设置项索引
int settingScrollOffset = 0; // 设置项滚动偏移

// 设置菜单项（带图标）
// 设置菜单项（带图标和尺寸信息）
const int settingCount = 13;
struct SettingItem {
  String name;
  IconType icon;
  int iconWidth;
  int iconHeight;
  float iconScale;  // 缩放比例，用于统一显示尺寸
};

SettingItem settingItems[settingCount] = {
  {"背光亮度", ICON_LIGHT, 32, 32, 0.5f},     // 32x32 缩放为 16x16
  {"时间设置", ICON_ALARM, 32, 32, 0.5f},     // 32x32 缩放为 16x16
  {"音量设置", ICON_PEN, 32, 32, 0.5f},  // 32x32 缩放为 16x16
  {"显示秒钟", ICON_TRUE, 16, 16, 1.0f},      // 16x16 不缩放
  {"启用新时钟", ICON_ALARM, 32, 32, 0.5f},   // 32x32 缩放为 16x16
  {"WiFi设置", ICON_WIFI, 16, 16, 1.0f},      // 16x16 不缩放
  {"系统信息", ICON_CODE, 32, 32, 0.5f},      // 32x32 缩放为 16x16
  {"恢复默认", ICON_EXIT, 16, 16, 1.0f},       // 16x16 不缩放
  {"是否校验", ICON_TRUE, 16, 16, 1.0f},
  {"主题色", ICON_TIAOSEBAN, 32, 32, 0.5f},
  {"熄屏时间", ICON_TABLE, 32, 32, 0.5f},
  {"蓝屏钙:)", ICON_WRONG, 32, 32, 0.5f},
  {"发送块大小", ICON_TABLE, 32, 32, 0.5f}
};

// 日期设置相关
int dateEditMode = 0; // 0：时 1：分 2：秒 3：年 4：月 5：日
int editingYear = 0;
int editingMonth = 0;
int editingDay = 0;

// 系统信息相关
unsigned long lastInfoUpdate = 0;

int CuoWuCiShu = 0;
int YunXuCuoWuCiShu = 10;
bool ShiFouShuRuPinYin = false;

struct QuadraticEquation {
  float a, b, c;
  bool valid;
};

// =============== 计算器相关全局变量 ===============
// 计算器相关常量定义
#define CALC_MODE_NORMAL 0      // 普通计算器
#define CALC_MODE_SCIENTIFIC 1  // 科学计算器
#define CALC_MODE_GRAPH 2       // 函数绘图
// 模式变量
int calcMode = CALC_MODE_NORMAL;      // 当前计算器模式
// 普通/科学计算器变量
String calcInput = "";
String calcResult = "0";
String calcResultSimplified = "";
int calcCursorX = 0, calcCursorY = 0;
int HuiTu_x = 0, HuiTu_y = 0;
bool showSimplified = true;
// 按钮定义
const char* calcButtonsNormal[4][5] = {
  {"7", "8", "9", "÷", "C"},
  {"4", "5", "6", "×", "←"},
  {"1", "2", "3", "-", "="},
  {"0", ".", "±", "+", "S"}
};
const char* calcButtonsScientific[5][5] = {
  {"7", "8", "9", "÷", "C"},
  {"4", "5", "6", "×", "sin"},
  {"1", "2", "3", "-", "cos"},
  {"0", ".", "±", "+", "tan"},
  {"(", ")", "√", "^", "="}
};

String BiaoDaShi = "";
int HuiTu_mode = 0;  //0表示输入表达式，1表示显示函数图像
double SuoXiaoBeiShu = 24;
int YuanDian_x = 119, YuanDian_y = 119;

String HanShuHuiZhiJianPan_ShuZi[2][10] = {
  {"1", "2", "3", "4", "5", "6", "7", "8", "9", "0"},
  {"+", "-", "*", "/", "(", ")", "^", ".", "sqrt", ""}
};
String HanShuHuiZhiJianPan_HanShu[8] = {"x", "sin", "cos", "tan", "pi", "e", "log", " ←"};

bool ShiFouShuRuBiaoDaShi = false;

// ============================================================扫雷游戏相关变量============================================================================================================
bool minesweeperActive = false;
const int minefieldWidth = 8;
const int minefieldHeight = 8;
const int totalMines = 10;
unsigned long lastCancalPress = 0;
// 游戏状态
enum GameState {
  GAME_PLAYING,
  GAME_WIN,
  GAME_LOSE
};

// 格子状态
enum CellState {
  CELL_HIDDEN,
  CELL_REVEALED,
  CELL_FLAGGED,
  CELL_MINE
};

// 游戏数据结构
struct MinesweeperGame {
  int cursorX = 0;
  int cursorY = 0;
  GameState state = GAME_PLAYING;
  CellState cells[8][8] = {CELL_HIDDEN};
  bool mines[8][8] = {false};
  bool initialized = false;
};

MinesweeperGame minesweeper;

// ===========================================================================电子书相关变量=================================================================================================
String ebookFiles[100];                   //最多存50个电子书名
int ebookFileCount = 0;                  //电子书的数量
int selectedEbook = 0;                   //选中了那个电子书
File currentEbook;
long ebookPosition = 0;                  //目前阅读的电子书的开始位置
String currentEbookName;
String currentPageText;
int subMode = 0;                         //电子书模式
int charsPerLine = 20;                   //每行多少字符
int lineHeight = 15;                     //行高
int leftMargin = 2;                      //左页边距
int charsPerPage = 250;                  //一页读取多少字符
// 在全局变量部分添加
struct FileEntry {
  String name;
  String fullPath;
  bool isDirectory;
};

FileEntry ebookEntries[100];  // 增加容量以支持更多文件和文件夹
int ebookEntryCount = 0;
String currentEbookPath = "/";  // 当前浏览路径

String currentEbookFullPath;     // 存储当前电子书的完整路径
long savedEbookPosition = 0;     // 进入编辑器前保存的阅读位置

// ========== 电子书阅读参数 ==========
#define SCREEN_WIDTH      240
#define LEFT_MARGIN       10
#define RIGHT_MARGIN      10
#define EFFECTIVE_WIDTH   (SCREEN_WIDTH - LEFT_MARGIN - RIGHT_MARGIN)  // 220
#define FONT_HEIGHT       24            // 汉字字体高度（根据实际使用的字体调整）
#define LINE_SPACING      2             // 行间距（ChineseDisplay.h 默认）
#define PAGE_LINES        9             // 每页显示行数
#define OVERLAP_RATIO     0.8f          // 翻页比例

// 计算重叠行数（至少1行，用于像素偏移法）
const int OVERLAP_LINES = max(1, (int)(PAGE_LINES * OVERLAP_RATIO));

// 普通文本翻页用
long currentPageStartPos = 0;   // 当前页起始字节位置
long currentPageSize = 0;       // 当前页占用的字节数
long prevPageSize = 0;          // 上一页的字节数（用于上一页计算）

// 富文本相关（可选）
bool isRichText = false;
long richPageStartPos = 0;

#define MAX_PAGE_LINES 10
struct RichLine {
  String text;
  FontType font;
  uint16_t color;
};
RichLine richPage[MAX_PAGE_LINES];
int richLineCount = 0;

// 普通文本
long readPlainPageSmart(File &file, long startPos, String &outPageText, long &nextPos, int maxLines);
void nextPagePlain();
void prevPagePlain();

// 富文本
long readRichPage(File &file, long startPos, int maxHeight);
void showRichPage(int startY);
void nextPageRich();
void prevPageRich();
// ===============================================================音乐播放相关变量==========================================================================================================
String musicFiles[100];                   //最多50个音乐文件名
int musicFileCount = 0;                  //音乐的数量
int selectedMusic = 0;                   //选中了那个音乐
bool isPlaying = false;                  //是否正在播放
bool musicModeActive = false;            //正在音乐模式
Audio audio;

// 音乐文件扩展名
const char* musicExtensions[] = {".mp3", ".wav", ".aac", ".m4a", ".MP3", ".WAV", ".AAC", ".M4A"};
const int musicExtCount = 8;


FileEntry musicEntries[100];
int musicEntryCount = 0;
String currentMusicPath = "/";
int YinLiang = 21;

//===========================================================文件管理器变量==============================================================================================================
enum AppMode {
  MODE_FILE_MANAGER,
  MODE_EREADER,
  MODE_MUSIC_PLAYER
};

AppMode currentMode = MODE_FILE_MANAGER;   // 当前应用模式
FileManager fm;                             // 文件管理器对象

//=====================================================其他变量=========================================================================================================================
bool ShiFouXiPing = false;                  //用来判断是否处于熄屏状态
int ShangYiCiAnNiuShiJian = 0;              //用来记录上一次按下按钮的时间，用于判断是否熄屏
bool ShiFouKaiQiJiaoYan = false;            //是否开启校验
long long int ShangYiCiBaoCunShiJian = 0;
int LiangPingShiJian = 15000;               //亮屏时间，单位是ms
bool ZhuangTaiShiFouBianHua = false;
// ============================================================================ 图片浏览相关 ===========================================================================================
#define MAX_IMAGE_FILES 100

struct ImageEntry {
  String name;
  String fullPath;
  bool isDirectory;
};

ImageEntry imageEntries[MAX_IMAGE_FILES];
int imageEntryCount = 0;
String currentImagePath = "/";          // 当前浏览的文件夹路径
int selectedImage = 0;                  // 列表中当前选中的索引

// 图片查看器状态
String viewingImagePath = "";           // 当前正在查看的图片完整路径
int imgOriginalWidth = 0, imgOriginalHeight = 0; // 原始尺寸
int scaleLevel = 8;                      // 缩放级别 (1,2,4,8)
int imgOffsetX = 0, imgOffsetY = 0;      // 图片偏移量
int viewingImageIndex = -1;               // 当前图片在列表中的索引（用于切换）
bool inImageViewer = false;               // 是否处于查看模式（用于区分列表和查看）

int lastMoveDirection = 0;      // 上次移动方向: 1=上,2=下,3=左,4=右,0=无
int currentStep = 10;           // 当前移动步长（像素），初始为10
// ======================================================================= 脚本浏览器相关 ====================================================================================================
#define MAX_SCRIPT_ENTRIES 100

struct ScriptEntry {
  String name;
  String fullPath;
  bool isDirectory;
};

ScriptEntry scriptEntries[MAX_SCRIPT_ENTRIES];
int scriptEntryCount = 0;
int selectedScriptIndex = 0;
String currentScriptPath = "/";
//==================================================================================函数声明===============================================================================================
void displayPositionSetting();  // 位置设置界面
void saveSettings();            // 保存设置到SPIFFS
void loadSettings();            // 从SPIFFS加载设置

// 计算器主函数
void JiSuanQi();
// 显示函数
void displayCalculator();
void displayNormalButtons();
void displayScientificButtons();
void handleCalcButton(String button);
// 数学辅助函数
int gcd(int a, int b);
String simplifyFraction(double numerator, double denominator);
String simplifySqrt(double value);
void displayWifiList();
void HuaKuai(int ShuZhi, int ZuiDaZhi, int ZuiXiaoZhi, int x, int y, int ChangDu, int GaoDu, uint16_t bgColor);

// ======================================================================================= 独立文本编辑器模块 ===============================================================================
#define MAX_LINE_WIDTH  240          // 显示区域最大宽度（像素）
#define LINE_HEIGHT     16           // 行高（像素）
#define VISIBLE_LINES   14           // 屏幕可显示行数（240/16≈15，留一点边距用14）
#define TAB_WIDTH       4            // Tab 替换为4个空格（可选）

// 键盘布局（与您原有的一致，只是索引调整）
const char editorKeyboard[4][13] = {
  {'1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '<'},
  {'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\\'},
  {'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '\n', '\n'},
  {'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', ' ', ' ', ' '}
};
const char editorKeyboardUpper[4][13] = {
  {'!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '<'},
  {'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '|'},
  {'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '\n', '\n'},
  {'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', ' ', ' ', ' '}
};

struct Editor {
  String fileName;           // 文件路径
  String content;            // 完整文本内容

  // 光标模型（基于物理行和字符索引）
  int physicalLine;          // 当前物理行索引（从0开始）
  int charInLine;            // 当前物理行内的字符偏移（从0开始）
  int subLineOffset;         // 当前物理行内因折行产生的子行偏移（从0开始） // 新增
  // 滚动偏移（单位：显示行数，即折行后的行）
  int scrollDisplayLine;

  // 输入相关
  bool keyboardActive;
  int kbCursorX, kbCursorY;
  bool shiftMode;
  bool capsLock;
  int inputMode;             // 0:英文, 1:拼音
  String pinyin;
  uint16_t candidates[20];
  int candidateCount;
  int candidateIndex;
  int candidateOffset;
};
Editor editor;

// 辅助函数声明
int getUTF8CharLen(char firstByte);
int getCharCount(const String& s);
int getCharWidth(char c);
int getStringWidth(const String& s);
void setCursorByCharIndex(int charIdx);  // 旧模型，已弃用，但保留以兼容其他模块（如有调用可删除）
int getBytePosFromCursor();              // 新模型：根据光标返回字节位置
std::vector<String> getPhysicalLines(const String& content);
int getDisplayLinesForPhysicalLine(const String& line);
int getTotalDisplayLines();
void getCursorDisplayPosition(int& displayLine, int& displayCol);
void setCursorByDisplayLine(int displayLine);
void ensureCursorVisible();

bool QiYongXinGaiDong = 1;

// HTTP 认证凭据
const char* http_username = "nnnnnnnb";
const char* http_password = "114514";

const char* KaiFaZheMoShi_password = "24825004503194182385";
//web服务器
WebServer server(80);  // 创建 Web 服务器
//主题色
uint16_t mainColor = COLOR_BLUE;

//===============================================================课程表相关变量=============================================================================================================
String KeChengBiao[8][5] = {
  {"语", "语", "语", "语", "语"},
  {"数", "数", "数", "数", "数"},
  {"英", "英", "英", "英", "英"},
  {"政", "政", "政", "政", "政"},
  {"史", "史", "史", "史", "史"},
  {"物", "物", "物", "物", "物"},
  {"化", "化", "化", "化", "化"},
  {"体", "体", "体", "体", "体"},
};
String KeChengMingCheng[14] = {"语", "数", "英", "政", "史", "物", "化", "体", "音", "美", "班", "地", "生", "信"};
int KeCheng_num = 0;
int KeCheng_x = 0;
int KeCheng_y = 0;
bool ShiFouKeYiGaiDong = false;

bool ZaoKe = true;
bool WanKe = true;
bool WanKe_XiuXi = true;

struct ClassTime {
  int startHour;
  int startMin;
  int endHour;
  int endMin;
};

// 示例：每天 7 节课，时间可自由调整
const ClassTime schedule[] = {
  {6, 50, 7, 50},//早课
  {8, 0, 8, 40},
  {8, 55, 9, 35},
  {10, 5, 10, 45},
  {10, 55, 11, 45},
  {14, 0, 14, 40},
  {14, 55, 15, 35},
  {15, 45, 16, 25},
  {16, 55, 16, 45},
  {},
  {}
};
const int numClasses = sizeof(schedule) / sizeof(schedule[0]);
int ShangYiCiTiShiShiJian = 0;

//快速显示常用字
const uint8_t glaph_ju[] = {
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xEF, 0xFE,
  0x3E, 0x1F, 0xF1, 0x99, 0xFF, 0xF7, 0xBB, 0xFF, 0xFB, 0xBB, 0xFF, 0xFA, 0x3B, 0xCF, 0xF8, 0xF8,
  0x07, 0xFE, 0xFB, 0xEF, 0xFE, 0xFB, 0xEF, 0xE6, 0x3B, 0xCF, 0xF6, 0xFA, 0x0F, 0xF6, 0xF9, 0xFF,
  0xF6, 0xFB, 0xFF, 0xF6, 0x1B, 0xFF, 0xF0, 0xFB, 0xC1, 0x87, 0xF0, 0x1F, 0xFF, 0xFB, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};

const uint8_t glaph_li[] = {
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xC7, 0xFF, 0xFF, 0xE7, 0xFF, 0xFF, 0xFC, 0x1F, 0xF8,
  0x03, 0xFF, 0xFF, 0xF3, 0x7F, 0xFF, 0xC7, 0x3F, 0xFE, 0xE3, 0x3F, 0xFE, 0xDB, 0x7F, 0xFE, 0xF0,
  0x7F, 0xFC, 0x0E, 0xFF, 0xFF, 0xE7, 0xFF, 0xFF, 0xEE, 0x1F, 0xE4, 0x01, 0xCF, 0xF3, 0xDB, 0xCF,
  0xF7, 0xDD, 0xCF, 0xF7, 0x80, 0xCF, 0xF7, 0x9F, 0xDF, 0xF7, 0xFF, 0xDF, 0xF7, 0xFE, 0x9F, 0xFF,
  0xFF, 0x1F, 0xFF, 0xFF, 0xBF, 0xFF, 0xFF, 0xFF,
};

const uint8_t glaph_shang[] = {
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xE7, 0xFF, 0xFF, 0xE7, 0xFF, 0xFF,
  0xE7, 0xFF, 0xFF, 0xE7, 0xFF, 0xFF, 0xE7, 0xFF, 0xFF, 0xE7, 0xFF, 0xFF, 0xE7, 0x1F, 0xFF, 0xE0,
  0x7F, 0xFF, 0xE7, 0xFF, 0xFF, 0xE7, 0xFF, 0xFF, 0xEF, 0xFF, 0xFF, 0xEF, 0xFF, 0xFF, 0xEF, 0xFF,
  0xFF, 0xEF, 0xFF, 0xFF, 0xEF, 0xFF, 0xFF, 0xE0, 0x03, 0xC0, 0x07, 0xFB, 0xEF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
};

const uint8_t glaph_xia[] = {
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFC, 0x03, 0xFE,
  0x00, 0x23, 0xE0, 0xE7, 0xFF, 0xFF, 0xE7, 0xFF, 0xFF, 0xE7, 0xFF, 0xFF, 0xE7, 0xFF, 0xFF, 0xE7,
  0xFF, 0xFF, 0xE0, 0x7F, 0xFF, 0xE6, 0x3F, 0xFF, 0xE7, 0xBF, 0xFF, 0xE7, 0xFF, 0xFF, 0xE7, 0xFF,
  0xFF, 0xE7, 0xFF, 0xFF, 0xE7, 0xFF, 0xFF, 0xE7, 0xFF, 0xFF, 0xEF, 0xFF, 0xFF, 0xEF, 0xFF, 0xFF,
  0xEF, 0xFF, 0xFF, 0xEF, 0xFF, 0xFF, 0xFF, 0xFF,
};

const uint8_t glaph_ke[] = {
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x9F, 0xF1, 0xFC, 0x47, 0xF8,
  0x81, 0xCF, 0xFF, 0xDD, 0xCF, 0xFF, 0xD0, 0xDF, 0xFF, 0xCD, 0x9F, 0xF9, 0xEC, 0x3F, 0xC1, 0xE1,
  0xFF, 0xDB, 0xFD, 0xCF, 0xFB, 0xFC, 0x07, 0xFB, 0x01, 0xFF, 0xFB, 0xF4, 0xFF, 0xFB, 0xE5, 0x7F,
  0xFA, 0x4D, 0x9F, 0xF1, 0xDD, 0xC7, 0xF3, 0xBD, 0xC1, 0xF6, 0x7D, 0xFF, 0xFF, 0xF9, 0xFF, 0xFF,
  0xF9, 0xFF, 0xFF, 0xFD, 0xFF, 0xFF, 0xFF, 0xFF,
};

const uint8_t glaph_hai[] = {
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xF3, 0xFE, 0x07, 0xF9,
  0x81, 0xFF, 0xFD, 0xFC, 0xFF, 0xFF, 0xFD, 0xFF, 0xFF, 0xFB, 0xFF, 0xFF, 0xF3, 0xFF, 0xF1, 0xE3,
  0xFF, 0xEB, 0xEB, 0x9F, 0xFB, 0xDB, 0xCF, 0xF3, 0xBB, 0xE7, 0xFB, 0x7B, 0xFF, 0xFB, 0xFB, 0xFF,
  0xFB, 0xFB, 0xFF, 0xE1, 0xFB, 0xFF, 0x8E, 0x1B, 0xFF, 0xFF, 0xE0, 0x7D, 0xFF, 0xF8, 0x03, 0xFF,
  0xFF, 0x1F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
};

const uint8_t glaph_you[] = {
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xE7, 0xFF, 0xFF, 0xE7, 0xFF, 0xFF, 0xEF, 0xFF, 0xFF,
  0xEE, 0x03, 0xFC, 0x01, 0xFF, 0xF3, 0xDF, 0xFF, 0xFF, 0x9F, 0xFF, 0xFF, 0xBC, 0xFF, 0xFF, 0x02,
  0x7F, 0xFE, 0x3E, 0x7F, 0xFE, 0xBE, 0x7F, 0xFD, 0x82, 0x7F, 0xFB, 0xBE, 0x7F, 0xF7, 0xBE, 0x7F,
  0xCF, 0x82, 0x7F, 0xFF, 0xBE, 0x7F, 0xFF, 0xBE, 0x7F, 0xFF, 0x3E, 0x7F, 0xFF, 0x7A, 0x7F, 0xFF,
  0x7C, 0x7F, 0xFF, 0xFE, 0xFF, 0xFF, 0xFF, 0xFF,
};

int32_t timeOffset = 0;  // 时间偏移（秒），可为正或负

// ======================================================================视频播放相关======================================================================================================
File videoFile;
uint32_t videoTotalFrames = 0;      // 可以不用，用于进度显示
uint32_t videoCurrentFrame = 0;
int64_t videoNextFrameTime = 0;
const int VIDEO_FPS = 6;            // 应与转换时一致
const uint64_t VIDEO_FRAME_INTERVAL = 1000 / VIDEO_FPS;

// 播放状态
bool videoPlaying = false;
bool videoPaused = false;
String currentVideoName;
String currentAudioName;
uint8_t* frameBuffer = nullptr;

// 音频任务控制标志
std::atomic<bool> audioShouldPlay{false};
std::atomic<bool> audioStopRequested{false};

unsigned long lastFpsTime = 0;
int frameCount = 0;
float actualFps = 0;

int lastFrameSize = 0;  // 上一帧的大小

// ========================================================================Python代码浏览相关===============================================================================
#define MAX_Python_ENTRIES 100
struct PythonEntry {
  String name;
  String fullPath;
  bool isDirectory;
};
PythonEntry PythonEntries[MAX_Python_ENTRIES];
int PythonEntryCount = 0;
int selectedPython = 0;
String currentPythonPath = "/";   // 当前浏览的目录
int CHUNK_SIZE = 512;   // 减小块大小，降低内存压力

//=======================================================蓝牙音频功能相关============================================
/*
  通过蓝牙连接蓝牙耳机播放音乐的功能在此项目中无限期放弃，因为所需内存不足，且这个问题无法解决（所需内存经测试至少100KB，目前最大可连续分配内存不足70KB）
*/
// ========================函数实现==================
// 这个函数用来获取文件名的哈希值（已完成）
unsigned long stringHash(const String &str) {
  unsigned long hash = 5381;
  for (int i = 0; i < str.length(); i++) {
    hash = ((hash << 5) + hash) + str.charAt(i); // hash * 33 + c
  }
  return hash;
}

// 这个函数用来判断是否是闰年（已完成）
bool isLeapYear(int year) {
  return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

// 获取某个月的天数（已完成）
int getDaysInMonth(int year, int month) {
  if (month == 2 && isLeapYear(year)) {
    return 29;
  }
  return monthDays[month - 1];
}

// 计算星期几（Zeller公式）（已完成）
int calculateDayOfWeek(int year, int month, int day) {
  if (month < 3) {
    month += 12;
    year--;
  }
  int k = year % 100;
  int j = year / 100;
  int h = (day + 13 * (month + 1) / 5 + k + k / 4 + j / 4 + 5 * j) % 7;
  // 转换：0=周六, 1=周日, 2=周一, ..., 6=周五
  return (h + 5) % 7 + 1; // 转换为1=周一, 7=周日
}

// 更新日期（基于经过的毫秒数）（已完成）
void updateOfflineDate() {
  static unsigned long lastDateUpdate = 0;
  unsigned long currentMillis = millis();

  // 每24小时更新一次日期
  if (currentMillis + MiaoXiuZheng * 1000 + FenXiuZheng * 60000 + ShiXiuZheng * 3600000 - lastDateUpdate >= 86400000) { // 24小时
    lastDateUpdate = currentMillis + MiaoXiuZheng * 1000 + FenXiuZheng * 60000 + ShiXiuZheng * 3600000;

    // 增加一天
    ri++;

    // 检查月份是否结束
    int daysInMonth = getDaysInMonth(nian, yue);
    if (ri > daysInMonth) {
      ri = 1;
      yue++;

      // 检查年份是否结束
      if (yue > 12) {
        yue = 1;
        nian++;
      }
    }

    // 更新星期
    xingqi = calculateDayOfWeek(nian, yue, ri);

    Serial.print("日期更新: ");
    Serial.print(nian);
    Serial.print("-");
    Serial.print(yue);
    Serial.print("-");
    Serial.print(ri);
    Serial.print(" 星期");
    Serial.println(xingqi);
  }
}

// 这个函数是写文件到SPIFFS中（已完成）
void writeFile(fs::FS &fs, const char * path, const char * message) {
  File file = fs.open(path, FILE_WRITE);
  if (!file) {
    Serial.println("- failed to open file for writing");
    return;
  }
  if (file.print(message)) {
    Serial.println("- file written");
  } else {
    Serial.println("- write failed");
  }
  file.close();
}

// 这个函数是从SPIFFS中读取文件（已完成）
String readFile(fs::FS &fs, const char * path) {
  File file = fs.open(path);
  if (!file || file.isDirectory()) {
    Serial.println("- failed to open file for reading");
    file.close();
    return "SPIFFS_error";
  } else {
    Serial.println("- read from file:");
    String SPIFFS_data = "";
    while (file.available()) {
      SPIFFS_data = String(SPIFFS_data) + String(char(file.read()));
    }
    file.close();
    return SPIFFS_data;
  }
}

// 扫描WiFi网络（已完成）
void scanWifiNetworks() {
  clearScreen(COLOR_BLACK);
  displayTextCenter(120, 50, "正在扫描WiFi...", COLOR_WHITE, COLOR_BLACK);

  // 开始扫描
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);

  wifiCount = WiFi.scanNetworks();

  if (wifiCount == 0) {
    clearScreen(COLOR_BLACK);
    displayTextCenter(120, 100, "未找到WiFi网络", COLOR_RED, COLOR_BLACK);
    displayTextCenter(120, 130, "按取消键返回", COLOR_WHITE, COLOR_BLACK);
    return;
  }

  // 存储WiFi信息
  for (int i = 0; i < min(wifiCount, 20); i++) {
    wifiNames[i] = WiFi.SSID(i);
    wifiRssi[i] = WiFi.RSSI(i);
    wifiEncrypted[i] = (WiFi.encryptionType(i) != WIFI_AUTH_OPEN);
  }

  // 按信号强度排序
  for (int i = 0; i < min(wifiCount, 20) - 1; i++) {
    for (int j = i + 1; j < min(wifiCount, 20); j++) {
      if (wifiRssi[j] > wifiRssi[i]) {
        // 交换
        String tempName = wifiNames[i];
        wifiNames[i] = wifiNames[j];
        wifiNames[j] = tempName;

        int tempRssi = wifiRssi[i];
        wifiRssi[i] = wifiRssi[j];
        wifiRssi[j] = tempRssi;

        bool tempEnc = wifiEncrypted[i];
        wifiEncrypted[i] = wifiEncrypted[j];
        wifiEncrypted[j] = tempEnc;
      }
    }
  }

  selectedWifiIndex = 0;
  wifiScrollOffset = 0;
  displayWifiList();
}

// 显示WiFi列表（已完成）
void displayWifiList() {
  tft.startWrite();
  clearScreen(COLOR_BLACK);

  // 标题
  displayTextCenter(120, 10, "选择WiFi网络", mainColor, COLOR_BLACK);

  // 显示WiFi列表（最多显示4个）
  int displayCount = min(4, wifiCount - wifiScrollOffset);

  for (int i = 0; i < displayCount; i++) {
    int index = wifiScrollOffset + i;
    int y = 40 + i * 40;

    // 绘制背景（如果被选中）
    if (index == selectedWifiIndex) {
      tft.fillRect(5, y - 5, 230, 35, mainColor);
    }

    // 显示WiFi名称
    String displayName = wifiNames[index];
    if (displayName.length() > 20) {
      displayName = displayName.substring(0, 17) + "...";
    }

    // 显示WiFi图标和名称
    if (wifiEncrypted[index]) {
      drawIcon(10, y, ICON_WIFI, COLOR_WHITE, COLOR_BLACK);
    } else {
      drawIcon(10, y, ICON_WIFI, COLOR_GREEN, COLOR_BLACK);
    }

    displayText(35, y, displayName.c_str(), (index == selectedWifiIndex) ? COLOR_BLACK : mainColor, (index == selectedWifiIndex) ? mainColor : COLOR_BLACK);

    // 显示信号强度
    int rssi = wifiRssi[index];
    int bars = 0;

    if (rssi > -50) bars = 4;
    else if (rssi > -60) bars = 3;
    else if (rssi > -70) bars = 2;
    else if (rssi > -80) bars = 1;

    // 绘制信号条
    for (int b = 0; b < 4; b++) {
      if (b < bars) {
        tft.fillRect(200 + b * 8, y + 12 - b * 3, 5, b * 3 + 3,
                     (rssi > -70) ? COLOR_GREEN :
                     (rssi > -80) ? COLOR_YELLOW : COLOR_RED);
      } else {
        tft.fillRect(200 + b * 8, y + 12 - b * 3, 5, b * 3 + 3, COLOR_DARKGRAY);
      }
    }
  }

  // 显示当前页数
  if (wifiCount > 4) {
    char pageInfo[20];
    sprintf(pageInfo, "%d-%d/%d",
            wifiScrollOffset + 1,
            min(wifiScrollOffset + 4, wifiCount),
            wifiCount);
    displayText(150, 150, pageInfo, COLOR_YELLOW, COLOR_BLACK);
  }
  tft.endWrite();
}

//显示键盘（已完成）
void displayKeyboard() {
  clearScreen(COLOR_BLACK);

  // 标题
  displayTextCenter(120, 10, "输入WiFi密码", mainColor, COLOR_BLACK);

  // 显示WiFi名称
  displayText(10, 30, ("WiFi: " + currentSsid).c_str(), mainColor, COLOR_BLACK);

  // 显示密码框
  tft.fillRect(10, 50, 220, 25, COLOR_WHITE);
  tft.drawRect(10, 50, 220, 25, COLOR_BLACK);

  // 初始显示密码
  updatePasswordDisplay();

  // 绘制整个键盘（只初始化时绘制一次）
  drawKeyboard();

}

// 绘制键盘（不绘制密码区域）（已完成）
void drawKeyboard() {
  int keyWidth = 15;
  int keyHeight = 20;
  int startX = 10;
  int startY = 90;

  // 绘制4行键盘
  for (int row = 0; row < 4; row++) {
    for (int col = 0; col < 13; col++) {
      redrawKey(col, row, false);
    }
  }

  // 绘制功能键行
  for (int col = 0; col < 4; col++) {
    redrawKey(col, 4, false);
  }

  // 设置初始光标
  updateCursorOnly();
}

// 只更新光标位置（不重绘整个键盘）（已完成）
void updateCursorOnly() {
  // 只重新绘制受影响的键（旧光标和新光标位置）
  static int lastCursorX = -1, lastCursorY = -1;

  if (lastCursorX != -1 && lastCursorY != -1) {
    // 清除旧光标高亮
    redrawKey(lastCursorX, lastCursorY, false);
  }

  // 绘制新光标高亮
  redrawKey(cursorX, cursorY, true);

  lastCursorX = cursorX;
  lastCursorY = cursorY;
}

// 重绘单个键（已完成）
void redrawKey(int x, int y, bool selected) {
  int keyWidth = 15;
  int keyHeight = 20;
  int startX = 10;
  int startY = 90;
  int funcStartY = startY + 4 * (keyHeight + 2) + 5;

  // 根据行数确定Y坐标
  int drawY;
  if (y == 4) {
    drawY = funcStartY;
  } else {
    drawY = startY + y * (keyHeight + 2);
  }

  // 根据行数确定X坐标和宽度
  int drawX, drawWidth;
  if (y == 4) {  // 功能键行
    // 功能键布局
    if (x == 0) {        // Shift
      drawX = startX;
      drawWidth = 40;
    } else if (x == 1) { // Caps
      drawX = startX + 45;
      drawWidth = 40;
    } else if (x == 2) { // 显示/隐藏
      drawX = startX + 90;
      drawWidth = 60;
    } else if (x == 3) { // 连接
      drawX = startX + 155;
      drawWidth = 60;
    }
  } else {  // 键盘行
    drawX = startX + x * (keyWidth + 2);
    drawWidth = keyWidth;
  }

  // 绘制键背景
  uint16_t bgColor;
  if (y == 4) {  // 功能键行
    // 根据功能键状态和选中状态确定背景色
    if (selected) {
      bgColor = mainColor;
    } else {
      // 未选中时，根据功能键状态显示不同颜色
      if (x == 0) {        // Shift
        bgColor = shiftMode ? COLOR_GREEN : COLOR_DARKGRAY;
      } else if (x == 1) { // Caps
        bgColor = capsLock ? COLOR_YELLOW : COLOR_DARKGRAY;
      } else if (x == 2) { // 显示/隐藏
        bgColor = showPassword ? COLOR_BLUE : COLOR_DARKGRAY;
      } else if (x == 3) { // 连接
        bgColor = COLOR_GREEN;
      } else {
        bgColor = COLOR_DARKGRAY;
      }
    }
  } else {  // 键盘行
    bgColor = selected ? COLOR_BLUE : COLOR_DARKGRAY;
  }

  // 绘制整个按键背景
  tft.fillRect(drawX, drawY, drawWidth, keyHeight, bgColor);

  // 绘制边框
  tft.drawRect(drawX, drawY, drawWidth, keyHeight, COLOR_WHITE);

  // 绘制键帽字符
  char keyChar = getKeyChar(x, y);

  if (keyChar != ' ') {
    String keyStr = String(keyChar);

    // 特殊键处理
    if (keyChar == '<') {
      displayText(drawX + 3, drawY + 5, "←", COLOR_WHITE, selected ? COLOR_BLUE : COLOR_DARKGRAY);
    } else {
      // 确定文字位置（居中）
      int textX = drawX + (drawWidth - 8) / 2;
      int textY = drawY + 5;

      Serial.println(keyStr.c_str());
      displayText(textX, textY, keyStr.c_str(), COLOR_WHITE, selected ? COLOR_BLUE : COLOR_DARKGRAY);
    }
  }

  // 如果是功能键，需要特殊绘制文字
  if (y == 4) {
    String funcText;
    uint16_t funcBgColor = selected ? COLOR_BLUE : COLOR_DARKGRAY;

    if (x == 0) {
      funcText = "Shift";
      if (shiftMode) funcBgColor = COLOR_GREEN;
    } else if (x == 1) {
      funcText = "Caps";
      if (capsLock) funcBgColor = COLOR_YELLOW;
    } else if (x == 2) {
      funcText = showPassword ? "隐藏" : "显示";
      if (showPassword) funcBgColor = COLOR_BLUE;
    } else if (x == 3) {
      funcText = "连接";
      funcBgColor = COLOR_GREEN;
    }

    int textX = drawX + (drawWidth - funcText.length() * 8) / 2;
    int textY = drawY + 5;

    if (x == 3) {  // 连接按钮特殊颜色
      displayText(textX, textY, funcText.c_str(),
                  COLOR_BLACK, COLOR_GREEN);
    } else {
      displayText(textX, textY, funcText.c_str(),
                  COLOR_WHITE, funcBgColor);
    }
  }
}

// 获取键对应的字符（已完成）
char getKeyChar(int x, int y) {
  if (y == 4) return ' ';  // 功能键行没有字符

  if (shiftMode) {
    return keyboardUpper[y][x];
  } else {
    return keyboard[y][x];
  }
}

// 更新密码显示区域（不重绘整个键盘）（已完成）
void updatePasswordDisplay() {
  // 只清除和重绘密码显示区域
  tft.fillRect(10, 50, 220, 25, COLOR_WHITE);

  String passwordDisplay;
  if (showPassword) {
    passwordDisplay = inputPassword;
  } else {
    for (int i = 0; i < inputPassword.length(); i++) {
      passwordDisplay += "*";
    }
  }

  displayText(15, 52, passwordDisplay.c_str(), COLOR_BLACK, COLOR_WHITE);

  // 绘制光标位置
  if (passwordDisplay.length() < 20) {
    int cursorPosX = 16 + passwordDisplay.length() * 10;
    tft.drawLine(cursorPosX, 52, cursorPosX, 72, COLOR_RED);
  }
}

// 处理键盘输入（已完成）
void handleKeyboardInput() {
  char keyChar = getKeyChar(cursorX, cursorY);

  // 检查是否是功能键行
  if (cursorY == 4) {
    if (cursorX == 0) {  // Shift
      shiftMode = !shiftMode;
      updateCursorOnly();
    } else if (cursorX == 1) {  // Caps Lock
      capsLock = !capsLock;
      shiftMode = capsLock;
      updateCursorOnly();
    } else if (cursorX == 2) {  // 显示/隐藏密码
      showPassword = !showPassword;
      updatePasswordDisplay();
      updateCursorOnly();
    } else if (cursorX == 3) {  // 连接
      connectToWiFi(currentSsid, inputPassword);
      return;
    }
  } else {
    // 处理键盘输入
    if (keyChar == '<') {  // 退格键
      if (inputPassword.length() > 0) {
        inputPassword.remove(inputPassword.length() - 1);
        updatePasswordDisplay();
      }
    } else if (keyChar != ' ') {
      inputPassword += keyChar;
      updatePasswordDisplay();
    }

    // 自动关闭Shift（如果不是Caps Lock）
    if (!capsLock) {
      shiftMode = false;
      updateCursorOnly();
    }
  }
}
// 连接WiFi（已完成）
void connectToWiFi(String ssid, String password) {
  wifiMode = 2;  // 连接中
  clearScreen(COLOR_BLACK);

  displayTextCenter(120, 80, "正在连接WiFi...", COLOR_YELLOW, COLOR_BLACK);
  displayTextCenter(120, 110, ("SSID: " + ssid).c_str(), COLOR_CYAN, COLOR_BLACK);

  // 显示连接动画
  int dots = 0;
  unsigned long lastDotTime = millis();

  WiFi.begin(ssid.c_str(), password.c_str());

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    attempts++;

    // 更新连接动画
    if (millis() - lastDotTime > 300) {
      lastDotTime = millis();
      dots = (dots + 1) % 4;

      // 清除动画区域
      tft.fillRect(100, 140, 40, 20, COLOR_BLACK);

      // 绘制动画点
      for (int i = 0; i < dots; i++) {
        tft.fillCircle(110 + i * 10, 150, 3, COLOR_BLUE);
      }
    }

    // 检查是否按下取消键
    button();
    if (buttonPressed[5]) {
      WiFi.disconnect();
      wifiMode = 0;
      displayWifiList();
      return;
    }
  }

  if (WiFi.status() == WL_CONNECTED) {
    // 连接成功
    clearScreen(COLOR_BLACK);
    displayTextCenter(120, 80, "连接成功!", COLOR_GREEN, COLOR_BLACK);
    displayTextCenter(120, 110, ("IP: " + WiFi.localIP().toString()).c_str(), COLOR_CYAN, COLOR_BLACK);

    // 保存WiFi配置到SPIFFS
    saveWifiConfig(ssid, password);

    // 更新时间
    configTime(timeZone * 3600, 0, ntpServer);

    // 设置路由
    server.on("/", handleRoot);
    server.on("/upload", HTTP_POST, []() {
      // 上传完成后的回调（此处可不做处理，因为上传过程由 handleUpload 接管）
      // 但为了完整性，可以什么都不做
    }, handleUpload);
    server.on("/download", handleDownload);
    server.on("/delete", HTTP_POST, handleDelete);
    server.onNotFound(handleNotFound);
    server.on("/mkdir", HTTP_POST, handleCreateFolder);
    server.on("/rmdir", HTTP_POST, handleDeleteFolder);

    server.begin();

    delay(2000);

    // 返回主界面
    mode = 1;
    wifiMode = 0;
    ZhuJieMian();
  } else {
    // 连接失败
    clearScreen(COLOR_BLACK);
    WiFi.disconnect(true);
    displayTextCenter(120, 80, "连接失败", COLOR_RED, COLOR_BLACK);
    displayTextCenter(120, 110, "请检查密码或信号", COLOR_WHITE, COLOR_BLACK);
    displayTextCenter(120, 140, "按任意键返回", COLOR_CYAN, COLOR_BLACK);

    // 等待按键
    while (true) {
      button();
      if (buttonPressed[0] || buttonPressed[1] || buttonPressed[2] ||
          buttonPressed[3] || buttonPressed[4] || buttonPressed[5]) {
        break;
      }
      delay(50);
    }

    wifiMode = 1;  // 返回密码输入
    displayKeyboard();
  }
}

// 保存WiFi配置到SPIFFS（已完成）
void saveWifiConfig(String ssid, String password) {
  // 保存SSID
  String fileName = "/" + ssid;
  File ssidFile = SPIFFS.open(fileName, FILE_WRITE);
  if (ssidFile) {
    ssidFile.print(password);
    ssidFile.close();
    Serial.println("SSID saved");
  } else {
    Serial.println("Failed to save SSID");
  }
}

//这是处理按钮输入的函数（已完成）
void button() {
  if (digitalRead(UP) == LOW && AnNiuZhuangTai[0] == false) {
    AnNiuAnXiaDeShiJian[0] = millis();
    AnNiuZhuangTai[0] = true;
  }

  if (digitalRead(UP) == HIGH && AnNiuZhuangTai[0] == true) {
    AnNiuSongKaiDeShiJian[0] = millis();
    AnNiuZhuangTai[0] = false;
    if (AnNiuSongKaiDeShiJian[0] - AnNiuAnXiaDeShiJian[0] >= 1000) {
      if ((!ShiFouKaiQiJiaoYan || ShiFouZhengChang()) && !ShiFouXiPing) buttonPressedLong[0] = true;
      ShangYiCiAnNiuShiJian = millis();
    } else if (AnNiuSongKaiDeShiJian[0] - AnNiuAnXiaDeShiJian[0] >= 100) {
      if (!ShiFouKaiQiJiaoYan || ShiFouZhengChang()) buttonPressed[0] = true;
      ShangYiCiAnNiuShiJian = millis();
    }
  }

  if (digitalRead(DOWN) == LOW && AnNiuZhuangTai[1] == false) {
    AnNiuAnXiaDeShiJian[1] = millis();
    AnNiuZhuangTai[1] = true;
  }

  if (digitalRead(DOWN) == HIGH && AnNiuZhuangTai[1] == true) {
    AnNiuSongKaiDeShiJian[1] = millis();
    AnNiuZhuangTai[1] = false;
    if (AnNiuSongKaiDeShiJian[1] - AnNiuAnXiaDeShiJian[1] >= 1000) {
      if ((!ShiFouKaiQiJiaoYan || ShiFouZhengChang()) && !ShiFouXiPing) buttonPressedLong[1] = true;
      ShangYiCiAnNiuShiJian = millis();
    } else if (AnNiuSongKaiDeShiJian[1] - AnNiuAnXiaDeShiJian[1] >= 100) {
      if (!ShiFouKaiQiJiaoYan || ShiFouZhengChang()) buttonPressed[1] = true;
      ShangYiCiAnNiuShiJian = millis();
    }
  }

  if (digitalRead(LEFT) == LOW && AnNiuZhuangTai[2] == false) {
    AnNiuAnXiaDeShiJian[2] = millis();
    AnNiuZhuangTai[2] = true;
  }

  if (digitalRead(LEFT) == HIGH && AnNiuZhuangTai[2] == true) {
    AnNiuSongKaiDeShiJian[2] = millis();
    AnNiuZhuangTai[2] = false;
    if (AnNiuSongKaiDeShiJian[2] - AnNiuAnXiaDeShiJian[2] >= 1000) {
      if ((!ShiFouKaiQiJiaoYan || ShiFouZhengChang()) && !ShiFouXiPing) buttonPressedLong[2] = true;
      ShangYiCiAnNiuShiJian = millis();
    } else if (AnNiuSongKaiDeShiJian[2] - AnNiuAnXiaDeShiJian[2] >= 100) {
      if (!ShiFouKaiQiJiaoYan || ShiFouZhengChang()) buttonPressed[2] = true;
      ShangYiCiAnNiuShiJian = millis();
    }
  }

  if (digitalRead(RIGHT) == LOW && AnNiuZhuangTai[3] == false) {
    AnNiuAnXiaDeShiJian[3] = millis();
    AnNiuZhuangTai[3] = true;
  }

  if (digitalRead(RIGHT) == HIGH && AnNiuZhuangTai[3] == true) {
    AnNiuSongKaiDeShiJian[3] = millis();
    AnNiuZhuangTai[3] = false;
    if (AnNiuSongKaiDeShiJian[3] - AnNiuAnXiaDeShiJian[3] >= 1000) {
      if ((!ShiFouKaiQiJiaoYan || ShiFouZhengChang()) && !ShiFouXiPing) buttonPressedLong[3] = true;
      ShangYiCiAnNiuShiJian = millis();
    } else if (AnNiuSongKaiDeShiJian[3] - AnNiuAnXiaDeShiJian[3] >= 100) {
      if (!ShiFouKaiQiJiaoYan || ShiFouZhengChang()) buttonPressed[3] = true;
      ShangYiCiAnNiuShiJian = millis();
    }
  }

  if (digitalRead(OK) == LOW && AnNiuZhuangTai[4] == false) {
    AnNiuAnXiaDeShiJian[4] = millis();
    AnNiuZhuangTai[4] = true;
  }

  if (digitalRead(OK) == HIGH && AnNiuZhuangTai[4] == true) {
    AnNiuSongKaiDeShiJian[4] = millis();
    AnNiuZhuangTai[4] = false;
    if (AnNiuSongKaiDeShiJian[4] - AnNiuAnXiaDeShiJian[4] >= 1000) {
      if ((!ShiFouKaiQiJiaoYan || ShiFouZhengChang()) && !ShiFouXiPing) buttonPressedLong[4] = true;
      ShangYiCiAnNiuShiJian = millis();
    } else if (AnNiuSongKaiDeShiJian[4] - AnNiuAnXiaDeShiJian[4] >= 100) {
      if (!ShiFouKaiQiJiaoYan || ShiFouZhengChang()) buttonPressed[4] = true;
      ShangYiCiAnNiuShiJian = millis();
    }
  }
  if (digitalRead(CANCEL) == LOW && AnNiuZhuangTai[5] == false) {
    AnNiuAnXiaDeShiJian[5] = millis();
    AnNiuZhuangTai[5] = true;
  }

  if (digitalRead(CANCEL) == HIGH && AnNiuZhuangTai[5] == true) {
    AnNiuSongKaiDeShiJian[5] = millis();
    AnNiuZhuangTai[5] = false;
    if (AnNiuSongKaiDeShiJian[5] - AnNiuAnXiaDeShiJian[5] >= 1000) {
      if ((!ShiFouKaiQiJiaoYan || ShiFouZhengChang()) && !ShiFouXiPing) buttonPressedLong[5] = true;
      ShangYiCiAnNiuShiJian = millis();
    } else if (AnNiuSongKaiDeShiJian[5] - AnNiuAnXiaDeShiJian[5] >= 100) {
      if (!ShiFouKaiQiJiaoYan || ShiFouZhengChang()) buttonPressed[5] = true;
      ShangYiCiAnNiuShiJian = millis();
    }
  }
}

//这个函数用来处理按钮（部分完成，等待添加后续功能，前面的屎山建议不要乱动，记得备份）
void WhatShouldButtonDo() {
  if (buttonPressed[0] == true) {
    Serial.println("短按上键");
    buttonPressed[0] = false;
    if (mode == 0) {
      mode = 1;
      ZhuJieMian();                              //当为时钟模式时切换到主菜单模式并执行相应函数，下面同理
    } else if (mode == 1) {
      tool--;                                    //当模式为主菜单时按下上键选择上一个
      if (tool < 0) tool = toolNumber - 1;  // 循环到最后一个
      ZhuJieMian();
    } else if (mode == 2) {
      if (wifiMode == 0) {  // WiFi列表
        selectedWifiIndex--;
        if (selectedWifiIndex < 0) {
          selectedWifiIndex = wifiCount - 1;
          wifiScrollOffset = max(0, wifiCount - 4);
        } else if (selectedWifiIndex < wifiScrollOffset) {
          wifiScrollOffset = max(0, selectedWifiIndex);
        }
        displayWifiList();
      } else if (wifiMode == 1) {  // 密码输入键盘
        cursorY--;
        if (cursorY < 0) {
          // 从键盘行到功能键行：特殊处理
          if (cursorX >= 0 && cursorX <= 12) {
            cursorY = 4;  // 直接跳到功能键行
          } else {
            cursorY = 3;  // 回到第四行
          }
        }
        // 只在光标位置改变时更新显示
        updateCursorOnly();
      }
    } else if (mode == 3) {  // 设置模式
      if (settingMode == 0) {  // 设置主菜单
        settingIndex--;
        if (settingIndex < 0) {
          settingIndex = settingCount - 1;
          settingScrollOffset = max(0, settingCount - 6);
        } else if (settingIndex < settingScrollOffset) {
          settingScrollOffset = max(0, settingIndex);
        }
        displaySettingMenu();
      } else if (settingMode == 1) {  // 亮度设置
        // 上键在亮度设置中增加亮度
        LiangDu = min(255, LiangDu + 10);
        analogWrite(BeiGuang, LiangDu);
        displayBrightnessSetting();
      } else if (settingMode == 2) {  // 时间设置
        switch (dateEditMode) {
          case 0:  // 小时
            ShiXiuZheng++;
            break;
          case 1:  // 分钟
            FenXiuZheng++;
            break;
          case 2:  // 秒钟
            MiaoXiuZheng++;
            break;
        }
        displayTimeSetting();
      } else if (settingMode == 3) {  // 音量设置
        YinLiang = min(21, YinLiang + 1);
        SheZhiYinLiang();
      } else if (settingMode == 4) {  // 显示秒设置
      } else if (settingMode == 5) {  // 启用新时钟
        settingMode = 0;
        displaySettingMenu();
      } else if (settingMode == 6) {  // 系统信息
        settingMode = 0;
        displaySettingMenu();
      } else if (settingMode == 10) {
        LiangPingShiJian = min(100 * 1000, LiangPingShiJian + 5 * 1000);
        SheZhiXiPingShiJian();
      } else if (settingMode == 12) {
        CHUNK_SIZE = min(2048, CHUNK_SIZE + 256);
        SheZhiKuaiDaXiao();
      }
    } else if (mode == 4) {
      Serial.println(calcMode);
      if (calcMode == CALC_MODE_NORMAL) {
        calcCursorY = (calcCursorY - 1 + 4) % 4;
        displayCalculator();
      } else if (calcMode == CALC_MODE_SCIENTIFIC) {
        calcCursorY = (calcCursorY - 1 + 5) % 5;
        displayCalculator();
      } else if (calcMode == CALC_MODE_GRAPH) {
        AnNiuChuLi_HuiTu(0);
      }
      return;
    } else if (mode == 5) {
      if (minesweeper.state == GAME_PLAYING) {
        if (minesweeper.cursorY > 0) {
          minesweeper.cursorY--;
        } else {
          minesweeper.cursorY = minefieldHeight - 1;
          if (minesweeper.cursorX > 0) {
            minesweeper.cursorX--;
          } else {
            minesweeper.cursorX = minefieldWidth - 1;
          }
        }
      }
      showMinesweeper();
    } else if (mode == 6) {
      if (subMode == 0) {
        if (selectedEbook > 0) {
          selectedEbook = (selectedEbook - 1 + ebookEntryCount + 1) % (ebookEntryCount + 1);
          showEbookList();
        } else {
          selectedEbook = ebookEntryCount;
          showEbookList();
        }

      } else if (subMode == 1) {
        if (isRichText) {
          prevPageRich();
        } else {
          // 原有普通文本的上一页
          prevPagePlain();
        }
      }
    } else if (mode == 7) {
      // 停止当前播放
      if (isPlaying) {
        audio.stopSong();
        isPlaying = false;
      }

      if (musicEntryCount > 0) {
        selectedMusic = (selectedMusic - 1 + musicEntryCount) % musicEntryCount;
        Serial.print("音乐选择更新为: ");
        Serial.println(selectedMusic);
      }
      showMusicList();
    } else if (mode == 8) {
      fm.handleKeyUp(0);
    } else if (mode == 9) {
      if (!inImageViewer) {
        // 列表模式：向上移动选中
        selectedImage = (selectedImage - 1 + imageEntryCount) % imageEntryCount;
        showImageList();
      } else {
        if (lastMoveDirection == 1) { // 3表示左
          // 步长递增（每次增加10，或乘1.5，这里选择加10，上限100）
          currentStep = min(100, currentStep + 10);
        } else {
          // 方向改变，重置步长
          currentStep = 10;
          lastMoveDirection = 1;
        }
        // 应用移动
        imgOffsetY -= currentStep;
        clampImageOffset();
        redrawImageViewer();
      }
    } else if (mode == 10) {
      handleEditorButton(0, false);
    } else if (mode == 11) {
      if (scriptEntryCount > 0) {
        selectedScriptIndex = (selectedScriptIndex - 1 + scriptEntryCount) % scriptEntryCount;
        showScriptList();
      }
    } else if (mode == 12) {
      if (!ShiFouKeYiGaiDong) {
        if (KeCheng_y > 0) {
          KeCheng_y -= 1;
        } else {
          KeCheng_y = 8;
        }
        if (KeCheng_y == 4) {
          KeCheng_y = 3;
        }
      } else {
        if (KeCheng_num > 0) {
          KeCheng_num -= 1;
        } else {
          KeCheng_num = 13;
        }
        KeChengBiao[KeCheng_y >= 4 ? KeCheng_y - 1 : KeCheng_y][KeCheng_x] = KeChengMingCheng[KeCheng_num];
      }
      XianShiKeChengBiao();
    } else if (mode == 13) {
      selectedPython = (selectedPython - 1 + PythonEntryCount) % PythonEntryCount;
      showPythonList();
    }
  }
  if (buttonPressed[1] == true) {
    Serial.println("短按下键");
    buttonPressed[1] = false;
    if (mode == 0) {
      mode = 1;
      ZhuJieMian();
    } else if (mode == 1) {
      tool++;
      if (tool >= toolNumber) tool = 0;  // 循环到第一个
      ZhuJieMian();
    } else if (mode == 2) {
      if (wifiMode == 0) {
        selectedWifiIndex++;
        if (selectedWifiIndex >= wifiCount) {
          selectedWifiIndex = 0;
          wifiScrollOffset = 0;
        } else if (selectedWifiIndex >= wifiScrollOffset + 4) {
          wifiScrollOffset = min(wifiCount - 4, selectedWifiIndex - 3);
        }
        displayWifiList();
      } else if (wifiMode == 1) {
        cursorY++;
        if (cursorY > 4) {
          // 从功能键行到键盘行：特殊处理
          cursorY = 0;  // 回到第一行
        } else if (cursorY == 4) {
          // 从第三行到功能键行：自动调整X坐标到有效范围
          if (cursorX > 3) cursorX = 0;  // 功能键行只有4列(0-3)
        }
        updateCursorOnly();
      }
    } else if (mode == 3) {
      if (settingMode == 0) {  // 设置主菜单
        settingIndex++;
        if (settingIndex >= settingCount) {
          settingIndex = 0;
          settingScrollOffset = 0;
        } else if (settingIndex >= settingScrollOffset + 6) {
          settingScrollOffset = min(settingCount - 6, settingIndex - 5);
        }
        displaySettingMenu();
      } else if (settingMode == 1) {  // 亮度设置
        // 下键减少亮度
        LiangDu = max(0, LiangDu - 10);
        analogWrite(BeiGuang, LiangDu);
        displayBrightnessSetting();
      } else if (settingMode == 2) {  // 时间设置
        switch (dateEditMode) {
          case 0:  // 小时
            ShiXiuZheng--;
            break;
          case 1:  // 分钟
            FenXiuZheng--;
            break;
          case 2:  // 秒钟
            MiaoXiuZheng--;
            break;
        }
        displayTimeSetting();
      } else if (settingMode == 3) {  // 音量设置
        YinLiang = max(0, YinLiang - 1);
        SheZhiYinLiang();
      } else if (settingMode == 4) {  // 显示秒设置
      } else if (settingMode == 5) {  // 启用新时钟
        settingMode = 0;
        displaySettingMenu();
      } else if (settingMode == 6) {  // 系统信息
        settingMode = 0;
        displaySettingMenu();
      } else if (settingMode == 10) {
        LiangPingShiJian = max(10 * 1000, LiangPingShiJian - 5 * 1000);
        SheZhiXiPingShiJian();
      } else if (settingMode == 12) {
        CHUNK_SIZE = max(128, CHUNK_SIZE - 256);
        SheZhiKuaiDaXiao();
      }
    } else if (mode == 4) {
      Serial.println(calcMode);
      if (calcMode == CALC_MODE_NORMAL) {
        calcCursorY = (calcCursorY + 1) % 4;
        displayCalculator();
      } else if (calcMode == CALC_MODE_SCIENTIFIC) {
        calcCursorY = (calcCursorY + 1) % 5;
        displayCalculator();
      } else if (calcMode == CALC_MODE_GRAPH) {
        AnNiuChuLi_HuiTu(1);
      }
      return;
    } else if (mode == 5) {
      if (minesweeper.state == GAME_PLAYING) {
        if (minesweeper.cursorY < minefieldHeight - 1) {
          minesweeper.cursorY++;
        } else {
          minesweeper.cursorY = 0;
          if (minesweeper.cursorX < minefieldWidth - 1) {
            minesweeper.cursorX++;
          } else {
            minesweeper.cursorX = 0;
          }
        }
      }
      showMinesweeper();
    } else if (mode == 6) {
      if (subMode == 0 && ebookEntryCount > 0) {
        // 在文件列表中向下移动
        selectedEbook = (selectedEbook + 1) % (ebookEntryCount + 1);
        showEbookList();
      } else if (subMode == 1) {
        if (isRichText) {
          if (currentEbook.available()) {
            nextPageRich();
          }
        } else {
          // 原有的普通文本下一页代码
          if (currentEbook.available()) {
            nextPagePlain();
          }
        }
      }
    } else if (mode == 7) {
      if (musicEntryCount > 0) {
        if (isPlaying) {
          audio.stopSong();
          isPlaying = false;
        }
        if (musicEntryCount > 0) {
          selectedMusic = (selectedMusic + 1) % musicEntryCount;
          Serial.print("音乐选择更新为: ");
          Serial.println(selectedMusic);
        }
        showMusicList();
      }
    } else if (mode == 8) {
      fm.handleKeyDown(0);
    } else if (mode == 9) {
      if (!inImageViewer) {
        selectedImage = (selectedImage + 1) % imageEntryCount;
        showImageList();
      } else {
        if (lastMoveDirection == 2) {
          // 步长递增
          currentStep = min(100, currentStep + 10);
        } else {
          // 方向改变，重置步长
          currentStep = 10;
          lastMoveDirection = 2;
        }
        // 应用移动
        imgOffsetY += currentStep;
        clampImageOffset();
        redrawImageViewer();
      }
    } else if (mode == 10) {
      handleEditorButton(1, false);
    } else if (mode == 11) {
      if (scriptEntryCount > 0) {
        selectedScriptIndex = (selectedScriptIndex + 1) % scriptEntryCount;
        showScriptList();
      }
    } else if (mode == 12) {
      if (!ShiFouKeYiGaiDong) {
        if (KeCheng_y < 8) {
          KeCheng_y += 1;
        } else {
          KeCheng_y = 0;
        }
        if (KeCheng_y == 4) {
          KeCheng_y = 5;
        }
      } else {
        if (KeCheng_num < 13) {
          KeCheng_num += 1;
        } else {
          KeCheng_num = 0;
        }
        KeChengBiao[KeCheng_y >= 4 ? KeCheng_y - 1 : KeCheng_y][KeCheng_x] = KeChengMingCheng[KeCheng_num];
      }
      XianShiKeChengBiao();
    } else if (mode == 13) {
      selectedPython = (selectedPython + 1) % PythonEntryCount;
      showPythonList();
    }
  }
  if (buttonPressed[2] == true) {
    Serial.println("短按左键");
    buttonPressed[2] = false;
    if (mode == 0) {
      mode = 1;
      ZhuJieMian();
    } else if (mode == 1) {
      tool--;
      if (tool < 0) tool = toolNumber - 1;  // 循环到最后一个
      ZhuJieMian();
    } else if (mode == 2) {
      if (wifiMode == 0) {  // WiFi列表
        // 左键功能同取消
        mode = 1;
        wifiMode = 0;
        ZhuJieMian();
      } else if (wifiMode == 1) {  // 密码输入键盘
        cursorX--;
        if (cursorY == 4) {  // 功能键行
          if (cursorX < 0) cursorX = 3;
        } else {  // 键盘行
          if (cursorX < 0) cursorX = 12;
        }
        updateCursorOnly();
      }
    } else if (mode == 3) {
      if (settingMode == 0) {  // 设置主菜单
        // 左键返回主界面
        mode = 1;
        ZhuJieMian();
      } else if (settingMode == 1) {  // 亮度设置
        // 左键减少亮度
        LiangDu = max(0, LiangDu - 10);
        analogWrite(BeiGuang, LiangDu);
        displayBrightnessSetting();
      } else if (settingMode == 2) {  // 时间设置
        // 左键切换编辑字段
        dateEditMode = (dateEditMode - 1 + 3) % 3;
        displayTimeSetting();
      } else if (settingMode == 3) {  // 音量设置
        YinLiang = max(0, YinLiang - 1);
        SheZhiYinLiang();
      } else if (settingMode == 4) {  // 显示秒设置
      } else if (settingMode == 5) {  // 启用新时钟
        settingMode = 0;
        displaySettingMenu();
      } else if (settingMode == 6) {  // 系统信息
        // 左键返回设置菜单
        settingMode = 0;
        displaySettingMenu();
      } else if (settingMode == 10) {
        LiangPingShiJian = max(10 * 1000, LiangPingShiJian - 5 * 1000);
        SheZhiXiPingShiJian();
      } else if (settingMode == 12) {
        CHUNK_SIZE = max(128, CHUNK_SIZE - 256);
        SheZhiKuaiDaXiao();
      }
    } else if (mode == 4) {
      Serial.println(calcMode);
      if (calcMode == CALC_MODE_NORMAL) {
        calcCursorX = (calcCursorX - 1 + 5) % 5;
        displayCalculator();
      } else if (calcMode == CALC_MODE_SCIENTIFIC) {
        calcCursorX = (calcCursorX - 1 + 5) % 5;
        displayCalculator();
      } else if (calcMode == CALC_MODE_GRAPH) {
        AnNiuChuLi_HuiTu(2);
      }
      return;
    } else if (mode == 5) {
      if (minesweeper.state == GAME_PLAYING) {
        if (minesweeper.cursorX > 0) {
          minesweeper.cursorX--;
        } else {
          minesweeper.cursorX = minefieldWidth - 1;
          if (minesweeper.cursorY > 0) {
            minesweeper.cursorY--;
          } else {
            minesweeper.cursorY = minefieldHeight - 1;
          }
        }
      }
      showMinesweeper();
    } else if (mode == 6) {
      if (subMode == 0 && ebookEntryCount > 0) {
        // 在文件列表中向下移动
        selectedEbook = (selectedEbook + 1) % (ebookEntryCount + 1);
        showEbookList();
      } else if (subMode == 1) {
        if (isRichText) {
          prevPageRich();
        } else {
          // 原有普通文本的上一页
          prevPagePlain();
        }
      }
    } else if (mode == 7) {
      if (musicEntryCount > 0) {
        // 停止当前播放
        if (isPlaying) {
          audio.stopSong();
          isPlaying = false;
        }

        if (musicEntryCount > 0) {
          selectedMusic = (selectedMusic - 1 + musicEntryCount) % musicEntryCount;
          Serial.print("音乐选择更新为: ");
          Serial.println(selectedMusic);
        }
        showMusicList();
      }
    } else if (mode == 8) {
      fm.handleKeyLeft(0);
    } else if (mode == 9) {
      if (!inImageViewer) {
        // 列表模式：左键一般作为返回上级（与电子书一致）
        selectedImage = (selectedImage - 1 + imageEntryCount) % imageEntryCount;
        showImageList();
      } else {
        if (lastMoveDirection == 3) { // 3表示左
          // 步长递增（每次增加10，或乘1.5，这里选择加10，上限100）
          currentStep = min(100, currentStep + 10);
        } else {
          // 方向改变，重置步长
          currentStep = 10;
          lastMoveDirection = 3;
        }
        // 应用移动
        imgOffsetX -= currentStep;
        clampImageOffset();
        redrawImageViewer();
      }
    } else if (mode == 10) {
      handleEditorButton(2, false);
    } else if (mode == 12) {
      if (!ShiFouKeYiGaiDong) {
        if (KeCheng_x > 0) {
          KeCheng_x -= 1;
        } else {
          KeCheng_x = 4;
        }
      } else {
        if (KeCheng_num > 0) {
          KeCheng_num -= 1;
        } else {
          KeCheng_num = 13;
        }
        KeChengBiao[KeCheng_y >= 4 ? KeCheng_y - 1 : KeCheng_y][KeCheng_x] = KeChengMingCheng[KeCheng_num];
      }
      XianShiKeChengBiao();
    } else if (mode == 13) {
      selectedPython = (selectedPython - 1 + PythonEntryCount) % PythonEntryCount;
      showPythonList();
    }
  }
  if (buttonPressed[3] == true) {
    Serial.println("短按右键");
    buttonPressed[3] = false;
    if (mode == 0) {
      mode = 1;
      ZhuJieMian();
    } else if (mode == 1) {
      tool++;
      if (tool >= toolNumber) tool = 0;  // 循环到第一个
      ZhuJieMian();
    } else if (mode == 2) {
      if (wifiMode == 0) {  // WiFi列表
        // 右键功能同确定
        if (wifiCount > 0 && selectedWifiIndex < wifiCount) {
          currentSsid = wifiNames[selectedWifiIndex];
          if (wifiEncrypted[selectedWifiIndex]) {
            wifiMode = 1;  // 进入密码输入
            inputPassword = "";
            cursorX = 0;
            cursorY = 0;
            shiftMode = false;
            displayKeyboard();
          } else {
            // 开放网络，直接连接
            connectToWiFi(currentSsid, "");
          }
        }
      } else if (wifiMode == 1) {  // 密码输入键盘
        cursorX++;
        if (cursorY == 4) {  // 功能键行
          if (cursorX > 3) cursorX = 0;
        } else {  // 键盘行
          if (cursorX > 12) cursorX = 0;
        }
        updateCursorOnly();
      }
    } else if (mode == 3) {
      if (settingMode == 0) {  // 设置主菜单
        // 右键功能同确定键
        handleSettingSelect();
      } else if (settingMode == 1) {  // 亮度设置
        // 右键增加亮度
        LiangDu = min(255, LiangDu + 10);
        analogWrite(BeiGuang, LiangDu);
        displayBrightnessSetting();
      } else if (settingMode == 2) {  // 时间设置
        // 右键切换编辑字段
        dateEditMode = (dateEditMode + 1) % 3;
        displayTimeSetting();
      } else if (settingMode == 3) {  // 音量设置
        YinLiang = min(21, YinLiang + 1);
        SheZhiYinLiang();
      } else if (settingMode == 4) {  // 显示秒设置
        // 右键切换开关
      } else if (settingMode == 5) {  // 位置设置
        settingMode = 0;
        displaySettingMenu();
      } else if (settingMode == 6) {  // 系统信息
        // 右键返回设置菜单
        settingMode = 0;
        displaySettingMenu();
      } else if (settingMode == 10) {
        LiangPingShiJian = min(100 * 1000, LiangPingShiJian + 5 * 1000);
        SheZhiXiPingShiJian();
      } else if (settingMode == 12) {
        CHUNK_SIZE = min(2048, CHUNK_SIZE + 256);
        SheZhiKuaiDaXiao();
      }
    } else if (mode == 4) {
      Serial.println(calcMode);
      if (calcMode == CALC_MODE_NORMAL) {
        calcCursorX = (calcCursorX + 1) % 5;
        displayCalculator();
      } else if (calcMode == CALC_MODE_SCIENTIFIC) {
        calcCursorX = (calcCursorX + 1) % 5;
        displayCalculator();
      } else if (calcMode == CALC_MODE_GRAPH) {
        AnNiuChuLi_HuiTu(3);
      }
      return;
    } else if (mode == 5) {
      if (minesweeper.state == GAME_PLAYING) {
        if (minesweeper.cursorX < minefieldWidth - 1) {
          minesweeper.cursorX++;
        } else {
          minesweeper.cursorX = 0;
          if (minesweeper.cursorY < minefieldHeight - 1) {
            minesweeper.cursorY++;
          } else {
            minesweeper.cursorY = 0;
          }
        }
      }
      showMinesweeper();
    } else if (mode == 6) {
      if (subMode == 0) {
        if (selectedEbook > 0) {
          selectedEbook = (selectedEbook - 1 + ebookEntryCount + 1) % (ebookEntryCount + 1);
          showEbookList();
        } else {
          selectedEbook = ebookEntryCount;
          showEbookList();
        }

      } else if (subMode == 1) {
        if (isRichText) {
          if (currentEbook.available()) {
            nextPageRich();
          }
        } else {
          // 原有的普通文本下一页代码
          if (currentEbook.available()) {
            nextPagePlain();
          }
        }
      }
    } else if (mode == 7) {
      if (isPlaying) {
        audio.stopSong();
        isPlaying = false;
      }
      if (musicEntryCount > 0) {
        selectedMusic = (selectedMusic + 1) % musicEntryCount;
        Serial.print("音乐选择更新为: ");
        Serial.println(selectedMusic);
      }
      showMusicList();
    } else if (mode == 8) {
      fm.handleKeyRight(0);
    } else if (mode == 9) {
      if (!inImageViewer) {
        // 列表模式：右键同下键
        selectedImage = (selectedImage + 1) % imageEntryCount;
        showImageList();
      } else {
        if (lastMoveDirection == 4) {
          // 步长递增
          currentStep = min(100, currentStep + 10);
        } else {
          // 方向改变，重置步长
          currentStep = 10;
          lastMoveDirection = 4;
        }
        // 应用移动
        imgOffsetX += currentStep;
        clampImageOffset();
        redrawImageViewer();
      }
    } else if (mode == 10) {
      handleEditorButton(3, false);
    } else if (mode == 12) {
      if (!ShiFouKeYiGaiDong) {
        if (mode == 12) {
          if (KeCheng_x < 4) {
            KeCheng_x += 1;
          } else {
            KeCheng_x = 0;
          }
        }
      } else {
        if (KeCheng_num < 13) {
          KeCheng_num += 1;
        } else {
          KeCheng_num = 0;
        }
        KeChengBiao[KeCheng_y >= 4 ? KeCheng_y - 1 : KeCheng_y][KeCheng_x] = KeChengMingCheng[KeCheng_num];
      }
    } else if (mode == 13) {
      selectedPython = (selectedPython + 1) % PythonEntryCount;
      showPythonList();
    }
  }
  if (buttonPressed[4] == true) {
    Serial.println("短按确定键");
    buttonPressed[4] = false;
    if (mode == 0) {
      mode = 1;
      ZhuJieMian();
      return;
    } else if (mode == 1) {
      if (tool == 0) {  // WiFi功能
        mode = 2;
        wifiMode = 0;
        setHanziFont(FONT_15x16);
        setAsciiFont(FONT_ASCII_8x16);
        scanWifiNetworks();
      } else if (tool == 1) {
        mode = 3;
        settingMode = 0;
        settingIndex = 0;
        settingScrollOffset = 0;
        setHanziFont(FONT_15x16);
        setAsciiFont(FONT_ASCII_8x16);
        displaySettingMenu();
      } else if (tool == 2) {
        mode = 4;
        JiSuanQi();
      } else if (tool == 3) {
        mode = 5;
        initMinesweeper();
        showMinesweeper();
      } else if (tool == 4) {
        mode = 6;
        if (subMode == 0) {
          showEbookList();
        } else if (subMode == 1) {
          showEbookPageSimple();
        }
      }  else if (tool == 5) {
        mode = 7;
        showMusicList();
        musicModeActive = true;
        audio.loop();
      } else if (tool == 6) {
        mode = 8;
        fm.setActive(1);
        fm.draw();
      } else if (tool == 7) {
        mode = 9;
        inImageViewer = false;
        browseImagePath("/");   // 初始浏览根目录
        showImageList();
      } else if (tool == 8) {
        mode = 11;
        browseScriptPath("/scripts");  // 或者 "/"
        showScriptList();
      } else if (tool == 9) {
        mode = 12;
        XianShiKeChengBiao();
      } else if (tool == 10) {
        mode = 13;
        browsePythonPath("/python");  // 可改为 "/" 扫描根目录
        showPythonList();
      } else {
        clearScreen(COLOR_BLACK);
        drawIconScaled(50, 100, ICON_WRONG, 2.0, COLOR_BLUE, COLOR_BLACK);
        displayText(100, 100, "功能开发中！", COLOR_RED, COLOR_BLACK);
        delay(1000);
        ZhuJieMian();
      }
    } else if (mode == 2) {
      if (wifiMode == 0) {  // WiFi列表
        if (wifiCount > 0 && selectedWifiIndex < wifiCount) {
          currentSsid = wifiNames[selectedWifiIndex];
          if (wifiEncrypted[selectedWifiIndex]) {
            wifiMode = 1;  // 进入密码输入
            inputPassword = "";
            cursorX = 0;
            cursorY = 0;
            shiftMode = false;
            displayKeyboard();
          } else {
            // 开放网络，直接连接
            connectToWiFi(currentSsid, "");
          }
        }
      } else if (wifiMode == 1) {  // 密码输入键盘
        handleKeyboardInput();
      }
    } else if (mode == 3) {
      handleSettingSelect();
    } else if (mode == 4) {
      Serial.println(calcMode);
      if (calcMode == CALC_MODE_NORMAL) {
        String button = String(calcButtonsNormal[calcCursorY][calcCursorX]);
        handleCalcButton(button);
      } else if (calcMode == CALC_MODE_SCIENTIFIC) {
        String button = String(calcButtonsScientific[calcCursorY][calcCursorX]);
        handleCalcButton(button);
      } else if (calcMode == CALC_MODE_GRAPH) {
        AnNiuChuLi_HuiTu(4);
      }
      return;
    } else if (mode == 5) {
      if (minesweeper.state == GAME_PLAYING) {
        revealCell(minesweeper.cursorX, minesweeper.cursorY);
      } else {
        initMinesweeper();
      }
      showMinesweeper();
    } else if (mode == 6) {
      if (subMode == 0) {
        if (selectedEbook == ebookEntryCount) {
          startNewFile();                       // 调用编辑器初始化函数
        } else if (ebookEntryCount > 0 && selectedEbook < ebookEntryCount) {
          if (ebookEntries[selectedEbook].isDirectory) {
            // 进入目录或返回上级
            browseEbookPath(ebookEntries[selectedEbook].fullPath);
            showEbookList();
          } else {
            // 打开文件
            subMode = 1;
            openEbook(ebookEntries[selectedEbook].fullPath);
          }
        }
      }
    } else if (mode == 7) {
      if (musicEntryCount > 0 && selectedMusic < musicEntryCount) {
        if (musicEntries[selectedMusic].isDirectory) {
          // 进入文件夹
          if (musicEntries[selectedMusic].name == "..") {
            browseMusicPath(musicEntries[selectedMusic].fullPath);  // 返回上级
          } else {
            browseMusicPath(musicEntries[selectedMusic].fullPath);  // 进入子目录
          }
          Serial.print("进入文件夹: ");
          Serial.println(musicEntries[selectedMusic].fullPath);
        } else {
          // 播放音乐文件
          if (!isPlaying) {
            playSelectedMusic();
          } else {
            // 如果正在播放，暂停/继续
            pauseResumeMusic();
          }
        }
      }
      showMusicList();
    } else if (mode == 8) {
      fm.handleKeyConfirm(0);
    } else if (mode == 9) {
      if (!inImageViewer) {
        // 列表模式：确认进入文件夹/查看图片
        if (imageEntryCount > 0 && selectedImage < imageEntryCount) {
          if (imageEntries[selectedImage].isDirectory) {
            // 进入文件夹
            browseImagePath(imageEntries[selectedImage].fullPath);
            showImageList();
          } else {
            // 进入查看模式
            enterImageViewer(imageEntries[selectedImage].fullPath, selectedImage);
          }
        }
      } else {
        // 查看模式：返回列表
        inImageViewer = false;
        showImageList(); // 刷新列表
      }
    } else if (mode == 10) {
      handleEditorButton(4, false);
    } else if (mode == 11) {
      if (scriptEntryCount == 0) return;
      ScriptEntry &selected = scriptEntries[selectedScriptIndex];
      if (selected.isDirectory) {
        if (selected.name == "..") {
          browseScriptPath(getParentPath(currentScriptPath));
        } else {
          browseScriptPath(selected.fullPath);
        }
        showScriptList();
      } else {
        runScript(selected.fullPath);
      }
    } else if (mode == 13) {
      handlePythonSelection();
    }
  }
  if (buttonPressed[5] == true) {
    Serial.println("短按取消键");
    buttonPressed[5] = false;
    if (mode == 1) {
      clearScreen(COLOR_BLACK);
      mode = 0;
      lastHours = -1;
      lastMinutes = -1;
      lastSeconds = -1;
      lastDateStr = "";
      lastWifiStatus = 0;
      ShiZhong();
    } else if (mode == 2) {
      if (wifiMode == 0) {  // WiFi列表 -> 返回主界面
        mode = 1;
        wifiMode = 0;
        ZhuJieMian();
      } else if (wifiMode == 1) {  // 密码输入 -> 返回WiFi列表
        wifiMode = 0;
        displayWifiList();
      } else if (wifiMode == 2) {  // 连接中 -> 返回WiFi列表
        wifiMode = 0;
        displayWifiList();
      }
    } else if (mode == 3) {
      if (settingMode == 0) {  // 设置主菜单 -> 返回主界面
        mode = 1;
        ZhuJieMian();
      } else if (settingMode == 1) {  // 亮度设置 -> 取消修改并返回
        // 恢复之前的亮度值
        String brightnessStr = readFile(SPIFFS, "/brightness.txt");
        if (brightnessStr != "" && brightnessStr != "SPIFFS_error") {
          LiangDu = brightnessStr.toInt();
          analogWrite(BeiGuang, LiangDu);
        }
        settingMode = 0;
        displaySettingMenu();
      } else if (settingMode == 2) {  // 时间设置 -> 取消修改并返回
        settingMode = 0;
        displaySettingMenu();
      } else if (settingMode == 3) {  // 日期设置
        mode = 1;
        ZhuJieMian();
      } else if (settingMode == 4) {  // 显示秒设置
        mode = 1;
        ZhuJieMian();
      } else if (settingMode == 5) {  // 启用新时钟
        mode = 1;
        ZhuJieMian();
      } else if (settingMode == 6) {  // 系统信息 -> 返回设置菜单
        settingMode = 0;
        displaySettingMenu();
      } else if (settingMode == 10) {
        settingMode = 0;
        displaySettingMenu();
      } else if (settingMode == 12) {
        settingMode = 0;
        displaySettingMenu();
      }
    } else if (mode == 4) {
      if (calcMode == CALC_MODE_NORMAL || calcMode == CALC_MODE_SCIENTIFIC) {
        mode = 1;  // 返回主界面
        ZhuJieMian();
      } else if (calcMode == CALC_MODE_GRAPH) {
        if (HuiTu_mode == 1) {
          HuiTu_mode = 0;
          HuiZhiHanShu();
        } else if (HuiTu_mode == 0) {
          calcMode = CALC_MODE_NORMAL;
          displayCalculator();
        }
      }
      return;
    } else if (mode == 5) {
      mode = 1;
      ZhuJieMian();
      Serial.println("退出扫雷");
    } else if (mode == 6) {
      if (subMode == 1) {
        // 退出阅读模式，保存进度
        saveEbookProgress();
        currentEbook.close();
        subMode = 0;
        showEbookList();
      } else {
        // 如果是根目录则退出，否则返回上级
        if (currentEbookPath == "/") {
          mode = 1; // 返回主菜单
          ZhuJieMian();
        } else {
          String parentPath = getParentPath(currentEbookPath);
          browseEbookPath(parentPath);
          showEbookList();
        }
      }
    } else if (mode == 7) {
      mode = 1;
      ZhuJieMian();
    } else if (mode == 8) {
      fm.handleKeyBack(0);
    } else if (mode == 9) {
      if (!inImageViewer) {
        // 列表模式：返回主菜单（可自定义，这里参照电子书：在根目录则退出，否则返回上级）
        if (currentImagePath == "/") {
          mode = 1; // 返回主界面
          ZhuJieMian();
        } else {
          String parentPath = getParentPath(currentImagePath);
          browseImagePath(parentPath);
          showImageList();
        }
      } else {
        // 查看模式：返回列表
        inImageViewer = false;
        showImageList(); // 刷新列表
      }
    } else if (mode == 10) {
      handleEditorButton(5, false);
    } else if (mode == 11) {
      if (currentScriptPath != "/") {
        browseScriptPath(getParentPath(currentScriptPath));
        showScriptList();
      } else {
        // 退出脚本模式，返回主菜单
        mode = 1;   // 假设你有主菜单模式
        ZhuJieMian();
      }
    } else if (mode == 12) {
      if (ShiFouKeYiGaiDong) {
        ShiFouKeYiGaiDong = false;
        saveKeChengBiao();
      } else {
        mode = 1;
        ZhuJieMian();
      }
    } else if (mode == 10086) {
      stopPlayback();
      mode = 1;
      ZhuJieMian();
    } else if (mode == 13) {
      if (currentPythonPath == "/") {
        mode = 1; // 返回主界面
        ZhuJieMian();
      } else {
        browsePythonPath(getParentPath(currentPythonPath));
        showPythonList();
      }
    }
  }
  if (buttonPressedLong[0] == true) {
    Serial.println("长按上键");
    buttonPressedLong[0] = false;
    if (calcMode == CALC_MODE_GRAPH && HuiTu_mode == 1) {
      if (SuoXiaoBeiShu < 50) {
        SuoXiaoBeiShu++;
        HuiZhiHanShu();
      }
    }
    if (mode == 8) {
      fm.handleKeyUp(1);
    }
    if (mode == 9 && inImageViewer) {
      if (scaleLevel > 1) {
        scaleLevel /= 2;
        clampImageOffset();
        redrawImageViewer();
      }
    }
    if (mode == 10) {
      handleEditorButton(0, true);
    }
    if (mode == 12) {
      if (KeCheng_y > 0) {
        KeCheng_y -= 1;
      } else {
        KeCheng_y = 8;
      }
      if (KeCheng_y == 4) {
        KeCheng_y = 3;
      }
      XianShiKeChengBiao();
    }
  }
  if (buttonPressedLong[1] == true) {
    Serial.println("长按下键");
    buttonPressedLong[1] = false;
    if (calcMode == CALC_MODE_GRAPH && HuiTu_mode == 1) {
      if (SuoXiaoBeiShu > 10) {
        SuoXiaoBeiShu--;
        HuiZhiHanShu();
      }
    }
    if (mode == 8) {
      fm.handleKeyDown(1);
    }
    if (mode == 9 && inImageViewer) {
      if (scaleLevel < 8) {
        scaleLevel *= 2;
        clampImageOffset();
        redrawImageViewer();
      }
    }
    if (mode == 10) {
      handleEditorButton(1, true);
    }
    if (mode == 12) {
      if (KeCheng_y < 8) {
        KeCheng_y += 1;
      } else {
        KeCheng_y = 0;
      }
      if (KeCheng_y == 4) {
        KeCheng_y = 5;
      }
      XianShiKeChengBiao();
    }
    // 电子书阅读模式 -> 进入编辑器
    if (mode == 6 && subMode == 1) {
      // 1. 保存当前阅读进度（到SD卡）
      saveEbookProgress();

      // 2. 记录当前阅读位置（用于退出后恢复）
      savedEbookPosition = ebookPosition;

      // 3. 关闭当前打开的文件
      if (currentEbook) {
        currentEbook.close();
      }

      // 4. 读取整个文件内容（注意：仅适用于小文件）
      File file = SD.open(currentEbookFullPath, FILE_READ);
      if (!file) {
        Serial.println("无法打开文件进行编辑");
        return;
      }
      if (file.size() > 20 * 1024) {
        Serial.println("文件过大，无法编辑");
        displayText(0, 100, "文件过大，无法编辑", COLOR_RED, COLOR_BLACK);
        delay(1500);
        // 重新打开原文件继续阅读
        openEbook(currentEbookFullPath);
        return;
      }
      if (currentEbookName.endsWith(".rich") || currentEbookName.endsWith(".RICH")) {
        // 提示无法编辑富文本
        displayText(0, 100, "无法编辑富文本文件", COLOR_RED, COLOR_BLACK);
        delay(1500);
        openEbook(currentEbookFullPath);
        return;
      }
      String content = file.readString();
      file.close();

      // 5. 调用编辑器初始化函数（这部分您已经实现）
      //    假设 initEditor 会设置 mode = 10 并绘制编辑器界面
      initEditor(currentEbookFullPath, content);
      return; // 跳过后续其他长按处理
    }
  }
  if (buttonPressedLong[2] == true) {
    Serial.println("长按左键");
    buttonPressedLong[2] = false;
    if (mode == 4 && (calcMode == CALC_MODE_NORMAL || calcMode == CALC_MODE_SCIENTIFIC)) {
      calcMode = CALC_MODE_GRAPH;
      Serial.println(calcMode);
      HuiZhiHanShu();
    } else if (mode == 8) {
      fm.handleKeyLeft(1);
    }
    if (mode == 9 && inImageViewer) {
      switchToPrevImage();
    }
    if (mode == 10) {
      handleEditorButton(2, true);
    }
    if (mode == 12) {
      if (KeCheng_x > 0) {
        KeCheng_x -= 1;
      } else {
        KeCheng_x = 4;
      }
      XianShiKeChengBiao();
    }
  }
  if (buttonPressedLong[3] == true) {
    Serial.println("长按右键");
    buttonPressedLong[3] = false;
    if (mode == 8) {
      fm.handleKeyRight(1);
    }
    if (mode == 9 && inImageViewer) {
      switchToNextImage();
    }
    if (mode == 10) {
      handleEditorButton(3, true);
    }
    if (mode == 12) {
      if (KeCheng_x < 8) {
        KeCheng_x += 1;
      } else {
        KeCheng_x = 0;
      }
      XianShiKeChengBiao();
    }
  }
  if (buttonPressedLong[4] == true) {
    Serial.println("长按确定键");
    buttonPressedLong[4] = false;
    if (mode == 4 && calcMode != CALC_MODE_GRAPH) {  // 计算器模式
      // 在普通模式和科学模式之间切换
      if (calcMode == CALC_MODE_NORMAL) {
        calcMode = CALC_MODE_SCIENTIFIC;
      } else if (calcMode == CALC_MODE_SCIENTIFIC) {
        calcMode = CALC_MODE_NORMAL;
      }
      calcCursorX = 0;
      calcCursorY = 0;
      displayCalculator();
    } else if (calcMode == CALC_MODE_GRAPH && mode == 4) {
      AnNiuChuLi_HuiTu(5);
    } else if (mode == 5) {
      if (minesweeper.state == GAME_PLAYING) {
        toggleFlag(minesweeper.cursorX, minesweeper.cursorY);
      }
      showMinesweeper();
    } else if (mode == 6 && subMode != 0) {
      if (isRichText) {
        richPageStartPos = 0;
        currentEbook.seek(0);
        readRichPage(currentEbook, 0, 240);
        showRichPage(10);
      } else {
        // 重置到开头
        currentPageStartPos = 0;
        ebookPosition = 0;
        prevPageSize = 0;
        String pageText;
        long nextPos;
        currentPageSize = readPlainPageSmart(currentEbook, 0, pageText, nextPos, PAGE_LINES);
        currentPageText = pageText;
        showEbookPageSimple();
      }
    } else if (mode == 8) {
      fm.handleKeyConfirm(1);
    }
    if (mode == 10) {
      handleEditorButton(4, true);
    }
    if (mode == 12) {
      if (!ShiFouKeYiGaiDong) {
        ShiFouKeYiGaiDong = true;
      } else {
        ShiFouKeYiGaiDong = false;
        saveKeChengBiao();
      }
      XianShiKeChengBiao();
    }
  }
  if (buttonPressedLong[5] == true) {
    Serial.println("长按取消键");
    buttonPressedLong[5] = false;
    if (mode == 8) {
      fm.handleKeyBack(1);
      mode = 1;
      ZhuJieMian();
    }
    if (mode == 10) {
      handleEditorButton(5, true);
    }
  }
}

//处理设置的(已完成)
void handleSettingSelect() {
  tft.startWrite();
  if (settingMode == 0) {  // 设置主菜单
    switch (settingIndex) {
      case 0:  // 背光亮度
        settingMode = 1;
        displayBrightnessSetting();
        break;

      case 1:  // 时间设置
        settingMode = 2;
        dateEditMode = 0;
        displayTimeSetting();
        break;

      case 2:  // 日期设置
        settingMode = 3;
        SheZhiYinLiang();
        break;

      case 3:  // 显示秒钟
        ShiFouXianShiMiao = !ShiFouXianShiMiao;
        displaySettingMenu();
        break;

      case 4:  // 启用新时钟
        QiYongXinGaiDong = !QiYongXinGaiDong;
        displaySettingMenu();
        break;

      case 5:  // WiFi设置
        mode = 2;  // 切换到WiFi模式
        wifiMode = 0;
        scanWifiNetworks();
        break;

      case 6:  // 系统信息
        settingMode = 6;
        lastInfoUpdate = 0;  // 强制刷新
        displaySystemInfo();
        break;

      case 7:  // 恢复默认
        // 恢复默认设置
        LiangDu = 200;
        ShiFouXianShiMiao = true;
        ShiJianWeiZhiX = 20;
        ShiJianWeiZhiY = 50;
        MiaoWeiZhiX = 200;
        MiaoWeiZhiY = 50;

        // 应用设置
        analogWrite(BeiGuang, LiangDu);
        saveSettings();

        // 提示
        clearScreen(COLOR_BLACK);
        displayTextCenter(120, 100, "已恢复默认设置", COLOR_GREEN, COLOR_BLACK);
        delay(1000);

        // 返回设置菜单
        settingMode = 0;
        displaySettingMenu();
        break;
      case 8:
        ShiFouKaiQiJiaoYan = !ShiFouKaiQiJiaoYan;
        saveSettings();
        mode = 0;
        clearScreen();
        ShiZhong();
        break;
      case 9:
        if (mainColor == COLOR_RED) {
          mainColor = COLOR_GREEN;
        } else if (mainColor == COLOR_GREEN) {
          mainColor = COLOR_BLUE;
        } else if (mainColor == COLOR_BLUE) {
          mainColor = COLOR_YELLOW;
        } else if (mainColor == COLOR_YELLOW) {
          mainColor = COLOR_CYAN;
        } else if (mainColor == COLOR_CYAN) {
          mainColor = COLOR_ORANGE;
        } else if (mainColor == COLOR_ORANGE) {
          mainColor = COLOR_WHITE;
        } else if (mainColor == COLOR_WHITE) {
          mainColor = COLOR_RED;
        }
        displaySettingMenu();
        break;
      case 10:
        settingMode = 10;
        SheZhiXiPingShiJian();
        break;
      case 11:
        LanPingGai();
        break;
      case 12:
        settingMode = 12;
        SheZhiKuaiDaXiao();
    }
  }
  else if (settingMode == 1) {  // 亮度设置 - 确定保存
    saveSettings();  // 保存设置
    settingMode = 0;
    displaySettingMenu();
  }
  else if (settingMode == 2) {  // 时间设置
    settingMode = 0;
    displaySettingMenu();
  }
  else if (settingMode == 3) {  // 音量设置
    audio.setVolume(YinLiang);
    settingMode = 0;
    displaySettingMenu();
  }
  else if (settingMode == 5) {  // 位置设置 - 确定保存
    settingMode = 0;
    displaySettingMenu();
  }
  else if (settingMode == 10) {
    settingMode = 0;
    displaySettingMenu();
  }
  else if (settingMode == 12) {
    settingMode = 0;
    displaySettingMenu();
  }
  tft.endWrite();
}

void SheZhiKuaiDaXiao() {
  tft.startWrite();
  HuaKuai(CHUNK_SIZE, 2048, 128, 30, 10, 170, 20, COLOR_GRAY);
  setAsciiFont(FONT_ASCII_8x16);
  displayText(170, 10, String(CHUNK_SIZE).c_str(), mainColor, COLOR_BLACK);
  tft.endWrite();
}

//主界面的辅助函数，用来匹配文字与图标（已完成）
void ZhuJieMian_FuZhu(String Name, int x, int y, uint16_t color, uint16_t bgcolor) {
  if (Name == "WiFi") drawIconScaled(x, y, ICON_WIFI, 2.0, color, bgcolor);
  if (Name == "设置") drawIconScaled(x, y, ICON_SETTING, 2.0, color, bgcolor);
  if (Name == "计算器") drawIcon(x, y, ICON_JISUANQI, color, bgcolor);
  if (Name == "扫雷") drawIcon(x, y, ICON_MINE, color, bgcolor);
  if (Name == "电子书") drawIcon(x, y, ICON_BOOK, color, bgcolor);
  if (Name == "音乐") drawIcon(x, y, ICON_MUSIC, color, bgcolor);
  if (Name == "文件管理") drawIcon(x, y, ICON_FILEMANNER, color, bgcolor);
  if (Name == "图片查看器") drawIcon(x, y, ICON_PICTURE, color, bgcolor);
  if (Name == "运行脚本") drawIcon(x, y, ICON_PEN, color, bgcolor);
  if (Name == "课程表") drawIcon(x, y, ICON_TABLE, color, bgcolor);
  if (Name == "运行长脚本") drawIcon(x, y, ICON_PYTHON, color, bgcolor);
}

//主界面函数（已完成）
void ZhuJieMian() {
  tft.startWrite();
  clearScreen(COLOR_BLACK);
  setHanziFont(FONT_32x32);
  setAsciiFont(FONT_ASCII_16x32);
  displayText(0, 70, ">", mainColor, COLOR_BLACK);

  // 确保 tool 在有效范围内
  if (tool < 0) tool = toolNumber - 1;
  if (tool >= toolNumber) tool = 0;

  // 计算要显示的4个工具的索引（循环显示）
  int index1 = (tool - 1 + toolNumber) % toolNumber;  // 上一个
  int index2 = tool;                                 // 当前
  int index3 = (tool + 1) % toolNumber;              // 下一个
  int index4 = (tool + 2) % toolNumber;              // 下两个

  // 显示四个工具项（始终显示4个，循环）
  displayText(50, 20, toolName[index1].c_str(), mainColor, COLOR_BLACK);
  ZhuJieMian_FuZhu(toolName[index1], 20, 20, mainColor, COLOR_BLACK);

  displayText(50, 70, toolName[index2].c_str(), mainColor, COLOR_BLACK);
  ZhuJieMian_FuZhu(toolName[index2], 20, 70, mainColor, COLOR_BLACK);

  displayText(50, 120, toolName[index3].c_str(), mainColor, COLOR_BLACK);
  ZhuJieMian_FuZhu(toolName[index3], 20, 120, mainColor, COLOR_BLACK);

  displayText(50, 170, toolName[index4].c_str(), mainColor, COLOR_BLACK);
  ZhuJieMian_FuZhu(toolName[index4], 20, 170, mainColor, COLOR_BLACK);
  tft.endWrite();
}

// 这是显示时间的函数（已完成）
void ShiZhong() {
  int hours;
  int minutes;
  int seconds;
  int currentWifiStatus = 0;
  String currentDateStr = String(nian) + String("年") + String(yue) + String("月") + String(ri) + String("日");

  if (WiFi.status() == WL_CONNECTED) {
    currentWifiStatus = 1;
  }  else {
    currentWifiStatus = -1;
  }

  struct tm timeinfo;
  getLocalTime(&timeinfo);

  hours = timeinfo.tm_hour;
  minutes = timeinfo.tm_min;
  seconds = timeinfo.tm_sec;
  ri = timeinfo.tm_mday;
  yue = timeinfo.tm_mon + 1;
  nian = timeinfo.tm_year + 1900;

  if (QiYongXinGaiDong) {
    File beijingFile = SD.open("/beijing.jpg", FILE_READ);
    TJpgDec.setJpgScale(1);
    TJpgDec.drawFsJpg(0, 0, beijingFile);
    beijingFile.close();

    tft.setTextSize(2);
    tft.setTextColor(currentWifiStatus == 1 ? COLOR_GREEN : COLOR_BLACK);
    tft.setCursor(100, 0);
    tft.print(currentWifiStatus == 1 ? "connected" : "disconnected");
    if (WiFi.status() == WL_CONNECTED) {
      tft.setCursor(10, 220);
      tft.print((String(nian) + "." + String(yue) + "." + String(ri)).c_str());
    }

    tft.setTextSize(7);
    tft.setTextColor(mainColor);
    tft.setCursor(80, 50);
    tft.print(hours >= 10 ? hours : "0" + String(hours));
    tft.setCursor(100, 140);
    tft.print(minutes >= 10 ? minutes : "0" + String(minutes));

    tft.setTextSize(2);
    tft.setCursor(200, 50);
    tft.print(seconds >= 10 ? seconds : "0" + String(seconds));
    if (JuLiShangXiaKeShiJian() >= 600 && JuLiShangXiaKeShiJian() <= 610 && ShiFouShangKe) {
      drawChineseFast(0, 0, glaph_ju, 24, 24, mainColor);
      drawChineseFast(25, 0, glaph_li, 24, 24, mainColor);
      drawChineseFast(50, 0, glaph_xia, 24, 24, mainColor);
      drawChineseFast(0, 25, glaph_ke, 24, 24, mainColor);
      drawChineseFast(25, 25, glaph_hai, 24, 24, mainColor);
      drawChineseFast(50, 25, glaph_you, 24, 24, mainColor);
      tft.setTextSize(2);
      tft.setCursor(0, 75);
      tft.print("10min");

      analogWrite(BeiGuang, LiangDu);
      ShiFouXiPing = false;
    }
    if (JuLiShangXiaKeShiJian() >= 300 && JuLiShangXiaKeShiJian() <= 310 && ShiFouShangKe) {
      drawChineseFast(0, 0, glaph_ju, 24, 24, mainColor);
      drawChineseFast(25, 0, glaph_li, 24, 24, mainColor);
      drawChineseFast(50, 0, glaph_xia, 24, 24, mainColor);
      drawChineseFast(0, 25, glaph_ke, 24, 24, mainColor);
      drawChineseFast(25, 25, glaph_hai, 24, 24, mainColor);
      drawChineseFast(50, 25, glaph_you, 24, 24, mainColor);
      tft.setTextSize(2);
      tft.setCursor(0, 75);
      tft.print("5min");
    }
    if (JuLiShangXiaKeShiJian() >= 0 && JuLiShangXiaKeShiJian() <= 60 && ShiFouShangKe) {
      drawChineseFast(0, 0, glaph_ju, 24, 24, mainColor);
      drawChineseFast(25, 0, glaph_li, 24, 24, mainColor);
      drawChineseFast(50, 0, glaph_xia, 24, 24, mainColor);
      drawChineseFast(0, 25, glaph_ke, 24, 24, mainColor);
      drawChineseFast(25, 25, glaph_hai, 24, 24, mainColor);
      drawChineseFast(50, 25, glaph_you, 24, 24, mainColor);
      tft.setTextSize(2);
      tft.setCursor(0, 75);
      tft.print(String(JuLiShangXiaKeShiJian()) + "s");
    }
    if (JuLiShangXiaKeShiJian() >= 120 && JuLiShangXiaKeShiJian() <= 130 && !ShiFouShangKe) {
      drawChineseFast(0, 0, glaph_ju, 24, 24, mainColor);
      drawChineseFast(25, 0, glaph_li, 24, 24, mainColor);
      drawChineseFast(50, 0, glaph_shang, 24, 24, mainColor);
      drawChineseFast(0, 25, glaph_ke, 24, 24, mainColor);
      drawChineseFast(25, 25, glaph_hai, 24, 24, mainColor);
      drawChineseFast(50, 25, glaph_you, 24, 24, mainColor);
      tft.setTextSize(2);
      tft.setCursor(0, 75);
      tft.print("2min");
    }
    if (JuLiShangXiaKeShiJian() >= 0 && JuLiShangXiaKeShiJian() <= 60 && !ShiFouShangKe) {
      drawChineseFast(0, 0, glaph_ju, 24, 24, mainColor);
      drawChineseFast(25, 0, glaph_li, 24, 24, mainColor);
      drawChineseFast(50, 0, glaph_shang, 24, 24, mainColor);
      drawChineseFast(0, 25, glaph_ke, 24, 24, mainColor);
      drawChineseFast(25, 25, glaph_hai, 24, 24, mainColor);
      drawChineseFast(50, 25, glaph_you, 24, 24, mainColor);
      tft.setTextSize(2);
      tft.setCursor(0, 75);
      tft.print(String(JuLiShangXiaKeShiJian()) + "s");
    }
    return;
  }

  // 只更新变化的部分
  if (lastWifiStatus != currentWifiStatus) {
    // 清除旧状态
    tft.fillRect(140, 0, 100, 16, COLOR_BLACK);
    // 显示新状态
    setAsciiFont(FONT_ASCII_8x16);
    displayText(100, 0, "connected", COLOR_GREEN, COLOR_BLACK);
    drawIcon(200, 0, ICON_ACCESS, COLOR_BLUE, COLOR_WHITE);
  }


  // 只更新变化的部分
  if (lastWifiStatus != currentWifiStatus) {
    // 清除旧状态
    tft.fillRect(100, 0, 100, 16, COLOR_BLACK);
    // 显示新状态
    setAsciiFont(FONT_ASCII_8x16);
    displayText(100, 0, "disconnected", COLOR_RED, COLOR_BLACK);
    drawIcon(200, 0, ICON_ACCESS_OFF, COLOR_BLUE, COLOR_WHITE);
  }

  // 更新时间（只更新变化的部分）
  // 小时
  setAsciiFont(FONT_ASCII_16x32);
  if (lastHours != hours) {
    // 清除小时区域
    tft.fillRect(ShiJianWeiZhiX, ShiJianWeiZhiY, 90, 75, COLOR_BLACK);  // 字体很大，需要大区域
    if (hours < 10) {
      displayTextScaled(ShiJianWeiZhiX, ShiJianWeiZhiY, (String("0") + String(hours) + String(":")).c_str(), mainColor, COLOR_BLACK, 2);
    } else {
      displayTextScaled(ShiJianWeiZhiX, ShiJianWeiZhiY, (String(hours) + String(":")).c_str(), mainColor, COLOR_BLACK, 2);
    }
    lastHours = hours;
  }

  // 分钟
  if (lastMinutes != minutes) {
    // 清除分钟区域
    tft.fillRect((ShiJianWeiZhiX + 100), ShiJianWeiZhiY, 100, 75, COLOR_BLACK);
    if (minutes < 10) {
      displayTextScaled((ShiJianWeiZhiX + 100), ShiJianWeiZhiY, (String("0") + String(minutes)).c_str(), mainColor, COLOR_BLACK, 2);
    } else {
      displayTextScaled((ShiJianWeiZhiX + 100), ShiJianWeiZhiY, String(minutes).c_str(), mainColor, COLOR_BLACK, 2);
    }
    lastMinutes = minutes;
  }

  //秒钟（只有ShiFouXianShiMiao为true时才显示）
  if (lastSeconds != seconds && ShiFouXianShiMiao == true) {
    tft.fillRect(MiaoWeiZhiX, MiaoWeiZhiY, 40, 40, COLOR_BLACK);
    setAsciiFont(FONT_ASCII_8x16);
    if (seconds < 10) {
      displayText(MiaoWeiZhiX, MiaoWeiZhiY, (String("0") + String(seconds)).c_str(), mainColor, COLOR_BLACK);
    } else {
      displayText(MiaoWeiZhiX, MiaoWeiZhiY, String(seconds).c_str(), mainColor, COLOR_BLACK);
    }
    lastSeconds = seconds;
  }

  // 日期（只在日期变化时更新）
  if (currentDateStr != lastDateStr) {
    // 清除日期区域
    tft.fillRect(10, 200, 220, 16, COLOR_BLACK);
    setAsciiFont(FONT_ASCII_8x16);
    setHanziFont(FONT_15x16);
    displayText(10, 200, currentDateStr.c_str(), COLOR_CYAN, COLOR_BLACK);
    lastDateStr = currentDateStr;
  }

  // 更新WiFi状态记录
  lastWifiStatus = currentWifiStatus;
}

// 显示设置主菜单（统一图标尺寸）（已完成）
void displaySettingMenu() {
  clearScreen(COLOR_BLACK);

  setAsciiFont(FONT_ASCII_8x16);
  setHanziFont(FONT_15x16);

  // 标题（带设置图标）
  drawIcon(10, 8, ICON_SETTING, mainColor, COLOR_BLACK);
  displayText(35, 10, "系统设置", mainColor, COLOR_BLACK);

  // 显示设置项（最多显示6个）
  int displayCount = min(6, settingCount - settingScrollOffset);

  for (int i = 0; i < displayCount; i++) {
    int index = settingScrollOffset + i;
    int y = 40 + i * 32;  // 行高32像素

    // 绘制背景（如果被选中）
    if (index == settingIndex) {
      tft.fillRect(5, y - 2, 230, 28, mainColor);
    }

    // 计算图标显示位置（垂直居中）
    int iconY = y + (28 - (settingItems[index].iconHeight * settingItems[index].iconScale)) / 2;

    // 显示图标（统一尺寸）
    drawIconScaled(10, iconY, settingItems[index].icon, settingItems[index].iconScale, COLOR_WHITE, (index == settingIndex) ? mainColor : COLOR_BLACK);

    // 显示设置项名称
    String displayName = settingItems[index].name;

    // 根据设置项添加状态指示
    if (index == 0) { // 背光亮度
      displayName += " (" + String(LiangDu) + ")";
    } else if (index == 3) { // 显示秒钟
      String statusStr = ShiFouXianShiMiao ? "开" : "关";
      displayName += " (" + statusStr + ")";
    } else if (index == 4) {
      String statusStr2 = QiYongXinGaiDong ? "启用" : "不启用";
      displayName += " (" + statusStr2 + ")";
    } else if (index == 8) {
      String statusStr1 = ShiFouKaiQiJiaoYan ? "开" : "关";
      displayName += " (" + statusStr1 + ")";
    } else if (index == 9) {
      String statusStr1;
      if (mainColor == COLOR_RED) {
        statusStr1 = "红";
      } else if (mainColor == COLOR_GREEN) {
        statusStr1 = "绿";
      } else if (mainColor == COLOR_BLUE) {
        statusStr1 = "蓝";
      } else if (mainColor == COLOR_YELLOW) {
        statusStr1 = "黄";
      } else if (mainColor == COLOR_CYAN) {
        statusStr1 = "青";
      } else if (mainColor == COLOR_ORANGE) {
        statusStr1 = "橙";
      } else if (mainColor == COLOR_WHITE) {
        statusStr1 = "白";
      }
      displayName += " (" + statusStr1 + ")";
    }

    // 计算文本起始位置（图标右侧留10像素间距）
    int textX = 10 + (settingItems[index].iconWidth * settingItems[index].iconScale) + 10;

    displayText(textX, y, displayName.c_str(), COLOR_WHITE, (index == settingIndex) ? mainColor : COLOR_BLACK);

    // 显示箭头（如果选中）
    if (index == settingIndex) {
      displayText(215, y, "<", COLOR_WHITE, mainColor);
    }
  }

  // 显示滚动提示
  if (settingCount > 6) {
    // 绘制滚动条
    int scrollBarHeight = 192;  // 6项×32=192
    int scrollBarWidth = 4;
    int scrollBarX = 230;
    int scrollBarY = 40;

    tft.drawRect(scrollBarX, scrollBarY, scrollBarWidth, scrollBarHeight, COLOR_GRAY);

    // 计算滑块位置
    int thumbHeight = scrollBarHeight * 6 / settingCount;
    int thumbY = scrollBarY + (settingScrollOffset * (scrollBarHeight - thumbHeight)) / (settingCount - 6);

    tft.fillRect(scrollBarX, thumbY, scrollBarWidth, thumbHeight, mainColor);

    // 显示页数
    String pageInfo;
    int totalPages = (settingCount + 5) / 6;  // 向上取整
    int currentPage = settingScrollOffset / 6 + 1;
    pageInfo = String(totalPages) + "/" + String(currentPage);
    displayText(220, 10, pageInfo.c_str(), COLOR_YELLOW, COLOR_BLACK);
  }
}

// 背光亮度设置界面（已完成）
void displayBrightnessSetting() {
  tft.startWrite();
  HuaKuai(LiangDu, 255, 0, 30, 10, 170, 20, COLOR_GRAY);
  drawIconScaled(10, 10, ICON_LIGHT, 0.5f, COLOR_YELLOW, COLOR_GRAY);
  setAsciiFont(FONT_ASCII_8x16);
  displayText(170, 10, String(LiangDu).c_str(), mainColor, COLOR_BLACK);
  tft.endWrite();
}

void SheZhiYinLiang() {
  tft.startWrite();
  HuaKuai(YinLiang, 21, 0, 30, 10, 170, 20, COLOR_GRAY);
  setAsciiFont(FONT_ASCII_8x16);
  displayText(170, 10, String(YinLiang).c_str(), mainColor, COLOR_BLACK);
  tft.endWrite();
}

void SheZhiXiPingShiJian() {
  tft.startWrite();
  int LiangPingShiJian_second = LiangPingShiJian / 1000;
  HuaKuai(LiangPingShiJian_second, 100, 5, 30, 10, 170, 20, COLOR_GRAY);
  setAsciiFont(FONT_ASCII_8x16);
  displayText(170, 10, String(LiangPingShiJian_second).c_str(), mainColor, COLOR_BLACK);
  tft.endWrite();
}

// 时间设置界面（使用时钟图标）（已完成）
void displayTimeSetting() {
  tft.startWrite();
  tft.fillScreen(COLOR_BLACK);
  setAsciiFont(FONT_ASCII_12x24);
  setHanziFont(FONT_24x24);

  // 1. 获取当前系统时间
  time_t now = time(nullptr);
  struct tm *timeinfo = localtime(&now);
  int hours = timeinfo->tm_hour;
  int minutes = timeinfo->tm_min;
  int seconds = timeinfo->tm_sec;

  // 2. 显示时、分、秒，高亮当前编辑字段
  // 小时
  displayText(30, 50, String(hours).c_str(),
              dateEditMode == 0 ? COLOR_BLACK : mainColor,
              dateEditMode == 0 ? mainColor : COLOR_BLACK);
  // 分钟
  displayText(90, 50, String(minutes).c_str(),
              dateEditMode == 1 ? COLOR_BLACK : mainColor,
              dateEditMode == 1 ? mainColor : COLOR_BLACK);
  // 秒钟
  displayText(180, 50, String(seconds).c_str(),
              dateEditMode == 2 ? COLOR_BLACK : mainColor,
              dateEditMode == 2 ? mainColor : COLOR_BLACK);
  // 分隔符
  displayText(60, 50, "/    /", mainColor, COLOR_TOUMING);

  // 3. 应用修正（如果有）
  if (ShiXiuZheng != 0 || FenXiuZheng != 0 || MiaoXiuZheng != 0) {
    // 计算总修正秒数
    long totalOffset = ShiXiuZheng * 3600 + FenXiuZheng * 60 + MiaoXiuZheng;
    // 新时间 = 当前时间 + 总偏移
    time_t newTime = now + totalOffset;
    // 转换为 struct timeval 并设置系统时间
    struct timeval tv = { newTime, 0 };
    settimeofday(&tv, nullptr);
    // 清零修正变量
    ShiXiuZheng = 0;
    FenXiuZheng = 0;
    MiaoXiuZheng = 0;
    // 可选：立即刷新显示（下一次 loop 会重新调用 displayTimeSetting）
  }

  tft.endWrite();
}

// 系统信息界面（使用代码图标）（已完成）
void displaySystemInfo() {
  clearScreen(COLOR_BLACK);

  // 标题（带代码图标）
  drawIconScaled(40, 10, ICON_CODE, 1.5, COLOR_YELLOW, COLOR_BLACK);
  displayText(80, 15, "系统信息", COLOR_YELLOW, COLOR_BLACK);

  // 更新系统信息（每秒更新一次）
  if (millis() - lastInfoUpdate > 1000) {
    lastInfoUpdate = millis();

    // 显示内存信息
    displayText(10, 50, "内存使用:", COLOR_WHITE, COLOR_BLACK);
    int freeHeap = ESP.getFreeHeap();
    int totalHeap = ESP.getHeapSize();
    int usedHeap = totalHeap - freeHeap;
    int usagePercent = (usedHeap * 100) / totalHeap;

    String memStr = String(freeHeap) + "/" + String(totalHeap) +
                    " (" + String(usagePercent) + "%)";
    displayText(100, 50, memStr.c_str(),
                (usagePercent > 80) ? COLOR_RED : COLOR_GREEN, COLOR_BLACK);

    // 绘制内存使用条
    int barWidth = 100;
    int barHeight = 8;
    int barX = 100;
    int barY = 65;

    tft.fillRect(barX, barY, barWidth, barHeight, COLOR_DARKGRAY);
    int fillWidth = (usagePercent * barWidth) / 100;
    tft.fillRect(barX, barY, fillWidth, barHeight,
                 (usagePercent > 80) ? COLOR_RED :
                 (usagePercent > 60) ? COLOR_YELLOW : COLOR_GREEN);
    tft.drawRect(barX, barY, barWidth, barHeight, COLOR_WHITE);

    // 显示WiFi信息
    displayText(10, 85, "WiFi状态:", COLOR_WHITE, COLOR_BLACK);
    if (WiFi.status() == WL_CONNECTED) {
      drawIcon(100, 85, ICON_WIFI, COLOR_GREEN, COLOR_BLACK);
      displayText(120, 85, "已连接", COLOR_GREEN, COLOR_BLACK);

      displayText(10, 105, "信号强度:", COLOR_WHITE, COLOR_BLACK);
      String rssiStr = String(WiFi.RSSI()) + "dBm";
      displayText(100, 105, rssiStr.c_str(),
                  (WiFi.RSSI() > -60) ? COLOR_GREEN :
                  (WiFi.RSSI() > -70) ? COLOR_YELLOW : COLOR_RED,
                  COLOR_BLACK);

      displayText(10, 125, "IP地址:", COLOR_WHITE, COLOR_BLACK);
      displayText(100, 125, WiFi.localIP().toString().c_str(), COLOR_CYAN, COLOR_BLACK);
    } else {
      drawIcon(100, 85, ICON_WIFI_LOCK, COLOR_RED, COLOR_BLACK);
      displayText(120, 85, "未连接", COLOR_RED, COLOR_BLACK);
    }

    // 显示时间信息
    displayText(10, 155, "系统运行:", COLOR_WHITE, COLOR_BLACK);
    unsigned long seconds = millis() / 1000;
    unsigned long minutes = seconds / 60;
    unsigned long hours = minutes / 60;
    unsigned long days = hours / 24;
    String uptimeStr = String(days) + "天" +
                       String(hours % 24) + "时" +
                       String(minutes % 60) + "分";
    displayText(100, 155, uptimeStr.c_str(), COLOR_CYAN, COLOR_BLACK);

    // 显示温度信息（ESP32）
    displayText(10, 185, "芯片温度:", COLOR_WHITE, COLOR_BLACK);
    float temp = temperatureRead(); // 注意：这个函数返回的是华氏度，需要转换
    float tempC = (temp - 32) * 5 / 9; // 转换为摄氏度
    String tempStr = String(tempC, 1) + "°C";
    displayText(100, 185, tempStr.c_str(),
                (tempC > 70) ? COLOR_RED :
                (tempC > 60) ? COLOR_YELLOW : COLOR_GREEN,
                COLOR_BLACK);

    // 显示版本信息
    displayText(10, 215, "固件版本:", COLOR_WHITE, COLOR_BLACK);
    displayText(100, 215, "V1.0.0", COLOR_CYAN, COLOR_BLACK);
  }

  // 显示返回提示
  displayTextCenter(120, 235, "按任意键返回", COLOR_WHITE, COLOR_BLACK);
}

// 位置设置界面函数（已完成）
void displayPositionSetting() {
  clearScreen(COLOR_BLACK);
  displayText(0, 0, "该功能已被废弃，按任意键退出", mainColor, COLOR_BLACK);
}

// 保存设置到SPIFFS的函数(已完成)
void saveSettings() {
  // 保存亮度设置
  File brightnessFile = SPIFFS.open("/brightness.txt", FILE_WRITE);
  if (brightnessFile) {
    brightnessFile.print(LiangDu);
    brightnessFile.close();
    Serial.println("亮度设置已保存");
  }

  // 保存秒钟显示设置
  File secondSettingFile = SPIFFS.open("/showsecond.txt", FILE_WRITE);
  if (secondSettingFile) {
    secondSettingFile.print(ShiFouXianShiMiao ? "1" : "0");
    secondSettingFile.close();
    Serial.println("秒钟设置已保存");
  }

  // 保存位置设置
  File positionFile = SPIFFS.open("/position.txt", FILE_WRITE);
  if (positionFile) {
    String posData = String(ShiJianWeiZhiX) + "," + String(ShiJianWeiZhiY) + "," +
                     String(MiaoWeiZhiX) + "," + String(MiaoWeiZhiY);
    positionFile.print(posData);
    positionFile.close();
    Serial.println("位置设置已保存");
  }

  // 保存时间修正值（如果需要）
  File timeCorrectionFile = SPIFFS.open("/timecorrection.txt", FILE_WRITE);
  if (timeCorrectionFile) {
    String timeData = String(lastHours) + "," + String(lastMinutes) + "," + String(lastSeconds);
    timeCorrectionFile.print(timeData);
    timeCorrectionFile.close();
    Serial.println("时间已保存");
  }

  // 保存日期（如果需要）
  File dateFile = SPIFFS.open("/date.txt", FILE_WRITE);
  if (dateFile) {
    String dateData = String(nian) + "," + String(yue) + "," + String(ri);
    dateFile.print(dateData);
    dateFile.close();
    Serial.println("日期设置已保存");
  }

  File JiaoYanFile = SPIFFS.open("/JiaoYan.txt", FILE_WRITE);
  if (JiaoYanFile) {
    String JiaoYan = ShiFouKaiQiJiaoYan ? "true" : "false";
    JiaoYanFile.print(JiaoYan);
    JiaoYanFile.close();
    Serial.println("日期设置已保存");
  }
}

// 从SPIFFS加载设置
void loadSettings() {
  // 加载亮度设置
  String brightnessStr = readFile(SPIFFS, "/brightness.txt");
  if (brightnessStr != "" && brightnessStr != "SPIFFS_error") {
    LiangDu = brightnessStr.toInt();
    LiangDu = constrain(LiangDu, 0, 255);  // 确保在0-255范围内
    analogWrite(BeiGuang, LiangDu);
    Serial.println("亮度设置已加载: " + brightnessStr);
  }

  // 加载秒钟显示设置
  String secondSettingStr = readFile(SPIFFS, "/showsecond.txt");
  if (secondSettingStr != "" && secondSettingStr != "SPIFFS_error") {
    ShiFouXianShiMiao = (secondSettingStr == "1");
    Serial.println("秒钟设置已加载: " + secondSettingStr);
  }

  // 加载位置设置
  String positionStr = readFile(SPIFFS, "/position.txt");
  if (positionStr != "" && positionStr != "SPIFFS_error") {
    int comma1 = positionStr.indexOf(',');
    int comma2 = positionStr.indexOf(',', comma1 + 1);
    int comma3 = positionStr.indexOf(',', comma2 + 1);

    if (comma1 != -1 && comma2 != -1 && comma3 != -1) {
      ShiJianWeiZhiX = positionStr.substring(0, comma1).toInt();
      ShiJianWeiZhiY = positionStr.substring(comma1 + 1, comma2).toInt();
      MiaoWeiZhiX = positionStr.substring(comma2 + 1, comma3).toInt();
      MiaoWeiZhiY = positionStr.substring(comma3 + 1).toInt();

      // 确保坐标在有效范围内
      ShiJianWeiZhiX = constrain(ShiJianWeiZhiX, 0, 239);
      ShiJianWeiZhiY = constrain(ShiJianWeiZhiY, 0, 239);
      MiaoWeiZhiX = constrain(MiaoWeiZhiX, 0, 239);
      MiaoWeiZhiY = constrain(MiaoWeiZhiY, 0, 239);

      Serial.println("位置设置已加载");
    }
  }

  // 加载时间修正值
  String timeCorrectionStr = readFile(SPIFFS, "/timecorrection.txt");
  if (timeCorrectionStr != "" && timeCorrectionStr != "SPIFFS_error") {
    int comma1 = timeCorrectionStr.indexOf(',');
    int comma2 = timeCorrectionStr.indexOf(',', comma1 + 1);
    if (comma1 != -1 && comma2 != -1) {
      ShiXiuZheng = timeCorrectionStr.substring(0, comma1).toInt();
      FenXiuZheng = timeCorrectionStr.substring(comma1 + 1, comma2).toInt();
      MiaoXiuZheng = timeCorrectionStr.substring(comma2 + 1).toInt();
      Serial.println("时间修正值已加载");
    }
  }

  // 加载日期
  String dateStr = readFile(SPIFFS, "/date.txt");
  if (dateStr != "" && dateStr != "SPIFFS_error") {
    int comma1 = dateStr.indexOf(',');
    int comma2 = dateStr.indexOf(',', comma1 + 1);
    if (comma1 != -1 && comma2 != -1) {
      nian = dateStr.substring(0, comma1).toInt();
      yue = dateStr.substring(comma1 + 1, comma2).toInt();
      ri = dateStr.substring(comma2 + 1).toInt();

      // 验证日期有效性
      if (nian >= 2000 && nian <= 2100 &&
          yue >= 1 && yue <= 12 &&
          ri >= 1 && ri <= getDaysInMonth(nian, yue)) {
        Serial.println("日期设置已加载");
      }
    }
  }
  String JiaoYanStr = readFile(SPIFFS, "/JiaoYan.txt");
  if (JiaoYanStr != "" && JiaoYanStr != "SPIFFS_error") {
    if (JiaoYanStr == "true") {
      ShiFouKaiQiJiaoYan = true;
    } else {
      ShiFouKaiQiJiaoYan = false;
    }
  }
}
//===================调试代码==============（已完成,可添加）
void debugWithSerial() {
  if (Serial.available()) {
    String command = Serial.readStringUntil('\n');
    command.trim();
    if (ShiFouShuRuBiaoDaShi) {
      BiaoDaShi = command;
      mode = 4;
      calcMode = CALC_MODE_GRAPH;
      HuiTu_mode = 1;
      HuiZhiHanShu();
      ShiFouShuRuBiaoDaShi = false;
      return;
    }
    if (command == "help") {
      Serial.println("给脸不要脸你个，自己写的都不认识");
      return;
    } else if (command == "help!!") {
      Serial.println("既然这么着急，我就大发慈悲告诉你吧");
      Serial.println("这里是串口调试功能，输入对应命令执行相应操作");
      Serial.println("help!!获取帮助");
      Serial.println("mode -number设置模式，目前共0-4，分别为时钟，主界面，Wifi，设置，计算器");
      Serial.println("info获取当前状态");
      Serial.println("reset重启（说实话不如EN来得快）");
      Serial.println("wifi -true/false开启或关闭Wifi");
      Serial.println("expr输入此命令后输入表达式，绘制该表达式");
      Serial.println("目前就这么多，祝你使用愉快");
      return;
    } else if (command == "mode 0") {
      Serial.println("mode=0");
      clearScreen(COLOR_BLACK);
      mode = 0;
      lastHours = -1;
      lastMinutes = -1;
      lastSeconds = -1;
      lastDateStr = "";
      lastWifiStatus = 0;
      ShiZhong();
      return;
    } else if (command == "mode 1") {
      Serial.println("mode=1");
      mode = 1;
      wifiMode = 0;
      ZhuJieMian();
      return;
    } else if (command == "mode 2") {
      Serial.println("mode=2");
      mode = 2;
      wifiMode = 0;
      setHanziFont(FONT_15x16);
      setAsciiFont(FONT_ASCII_8x16);
      scanWifiNetworks();
      return;
    } else if (command == "info") {
      Serial.printf("可用堆内存: %d 字节\n", ESP.getFreeHeap());
      Serial.printf("最小空闲堆内存: %d 字节\n", ESP.getMinFreeHeap());
      Serial.printf("最大分配堆内存: %d 字节\n", ESP.getMaxAllocHeap());
      Serial.printf("堆大小: %d 字节\n", ESP.getHeapSize());
      Serial.printf("WiFi状态:");
      if (WiFi.status() == WL_CONNECTED) {
        Serial.println("WL_CONNECTED");
        Serial.printf("SSID: %s\n", WiFi.SSID().c_str());
        Serial.printf("信号强度: %d dBm\n", WiFi.RSSI());
        Serial.printf("IP地址: %s\n", WiFi.localIP().toString().c_str());
        Serial.printf("网关: %s\n", WiFi.gatewayIP().toString().c_str());
        Serial.printf("子网掩码: %s\n", WiFi.subnetMask().toString().c_str());
        Serial.printf("DNS: %s\n", WiFi.dnsIP().toString().c_str());
      } else {
        Serial.println("WL_DISCONNECTED");
      }
      Serial.printf("CPU频率: %d MHz\n", ESP.getCpuFreqMHz());
      Serial.printf("芯片温度: %.1f °C\n", temperatureRead());
      return;
    } else if (command == "reset") {
      ESP.restart();
    } else if (command == "wifi true") {
      WiFi.mode(WIFI_STA);
      return;
    } else if (command == "wifi false") {
      WiFi.mode(WIFI_OFF);
      return;
    } else if (command == "mode 3") {
      mode = 3;
      Serial.println("mode=3");
      settingMode = 0;
      settingIndex = 0;
      settingScrollOffset = 0;
      setHanziFont(FONT_15x16);
      setAsciiFont(FONT_ASCII_8x16);
      displaySettingMenu();
      return;
    } else if (command == "mode 4") {
      mode = 4;
      Serial.println("mode=4");
      JiSuanQi();
      return;
    } else if (command == "expr") {
      ShiFouShuRuBiaoDaShi = true;
      return;
    } else if (command == "JiaoYan 1") {
      ShiFouKaiQiJiaoYan = true;
    } else if (command == "JiaoYan 0") {
      ShiFouKaiQiJiaoYan = false;
    } else if (command == "test") {
      clearScreen(COLOR_WHITE);
      mode = 10086;
      analogWrite(BeiGuang, LiangDu);
      LiangPingShiJian = 11451400;
      startPlayback("/test.mjpeg", "/test.mp3");
    } else {
      Serial.println("给脸不要脸你个，没有你还瞎写");
      CuoWuCiShu++;
      if (CuoWuCiShu >= YunXuCuoWuCiShu) {
        LanPingGai();
      }
    }
  }
}

void LanPingGai() {
  //蓝屏钙，好喝的钙
  clearScreen(COLOR_BLUE);
  setAsciiFont(FONT_ASCII_16x32);
  setHanziFont(FONT_32x32);
  displayText(10, 10, ":D 争高直指，千百成峰", COLOR_WHITE, COLOR_BLUE);
  setAutoWrap(true);
  setAsciiFont(FONT_ASCII_8x16);
  setHanziFont(FONT_15x16);
  displayText(10, 50, "  你的设备目前遇到了亿些问题，目前DIE了，请联系开发者（联系了也没用）", COLOR_WHITE, COLOR_BLUE);
  delay(5000);
  ESP.restart();
}

// =============== 分数化简函数 ===============
int gcd(int a, int b) {
  a = abs(a);
  b = abs(b);
  while (b != 0) {
    int t = b;
    b = a % b;
    a = t;
  }
  return a;
}

String simplifyFraction(double numerator, double denominator) {
  if (denominator == 0) return "错误";
  if (numerator == 0) return "0";

  long num1 = round(numerator * 1e6);
  long num2 = round(denominator * 1e6);
  long g = gcd(abs(num1), abs(num2));

  if (g == 0) return "0";

  num1 /= g;
  num2 /= g;

  if (num2 == 1) {
    return String(num1);
  } else if (num2 == -1) {
    return String(-num1);
  } else {
    return String(num1) + "/" + String(num2);
  }
}

String simplifySqrt(double value) {
  if (value < 0) return "错误";

  if (fabs(round(value) - value) < 1e-6) {
    int n = (int)round(value);
    int outside = 1;
    int inside = 1;

    for (int i = (int)sqrt(n); i >= 2; i--) {
      if (n % (i * i) == 0) {
        outside *= i;
        n /= (i * i);
      }
    }

    inside = n;

    if (inside == 1) {
      return String(outside);
    } else if (outside == 1) {
      return "√" + String((int)value);
    } else {
      return String(outside) + "√" + String(inside);
    }
  }

  return String(sqrt(value), 6);
}

// =============== 计算器显示函数 ===============
void displayCalculator() {
  tft.startWrite();
  clearScreen(COLOR_BLACK);

  // 显示标题
  displayText(10, 5, "计算器", COLOR_CYAN, COLOR_BLACK);

  // 显示模式
  if (calcMode == CALC_MODE_NORMAL) {
    displayText(150, 5, "普通", COLOR_YELLOW, COLOR_BLACK);
  } else {
    displayText(150, 5, "科学", COLOR_YELLOW, COLOR_BLACK);
  }

  // 显示化简开关
  displayText(180, 5, showSimplified ? "化简" : "不化简", COLOR_GREEN, COLOR_BLACK);

  // 显示计算区域背景
  for (int y = 25; y < 65; y++) {
    for (int x = 10; x < 230; x++) {
      displayChar(x, y, " ", COLOR_BLACK, COLOR_WHITE);
    }
  }

  // 显示输入表达式
  int inputWidth = calculateTextWidth(calcInput.c_str());
  int displayX = max(230 - inputWidth, 15);
  displayText(displayX, 30, calcInput.c_str(), COLOR_BLACK, COLOR_WHITE);

  // 显示结果
  displayText(10, 70, "结果:", COLOR_WHITE, COLOR_BLACK);

  for (int y = 85; y < 115; y++) {
    for (int x = 10; x < 230; x++) {
      displayChar(x, y, " ", COLOR_BLACK, mainColor);
    }
  }

  String displayResult = calcResult;
  if (showSimplified && calcResultSimplified != "" && calcResult != "错误") {
    displayResult = calcResult + "=" + calcResultSimplified;
  }

  int resultWidth = calculateTextWidth(displayResult.c_str());
  displayX = max(230 - resultWidth, 15);
  displayText(displayX, 95, displayResult.c_str(), mainColor, COLOR_BLACK);

  // 显示按钮网格
  if (calcMode == CALC_MODE_NORMAL) {
    displayNormalButtons();
  } else {
    displayScientificButtons();
  }
  tft.endWrite();
}

void displayNormalButtons() {
  int startX = 10, startY = 120;
  int btnWidth = 44, btnHeight = 28;

  for (int row = 0; row < 4; row++) {
    for (int col = 0; col < 5; col++) {
      int x = startX + col * btnWidth;
      int y = startY + row * btnHeight;

      // 按钮背景
      for (int by = y; by < y + btnHeight; by++) {
        for (int bx = x; bx < x + btnWidth - 2; bx++) {
          uint16_t bgColor = (row == calcCursorY && col == calcCursorX) ? COLOR_YELLOW : COLOR_BLACK;
          displayChar(bx, by, " ", mainColor, bgColor);
        }
      }

      // 按钮文本
      int textWidth = calculateTextWidth(calcButtonsNormal[row][col]);
      int textX = x + (btnWidth - textWidth) / 2;
      displayText(textX, y + 10, calcButtonsNormal[row][col], mainColor, (row == calcCursorY && col == calcCursorX) ? COLOR_YELLOW : COLOR_BLACK);
    }
  }
}

void displayScientificButtons() {
  int startX = 10, startY = 120;
  int btnWidth = 44, btnHeight = 22;

  for (int row = 0; row < 5; row++) {
    for (int col = 0; col < 5; col++) {
      int x = startX + col * btnWidth;
      int y = startY + row * btnHeight;

      // 按钮背景
      for (int by = y; by < y + btnHeight; by++) {
        for (int bx = x; bx < x + btnWidth - 2; bx++) {
          uint16_t bgColor = (row == calcCursorY && col == calcCursorX) ? COLOR_YELLOW : COLOR_BLACK;
          displayChar(bx, by, " ", mainColor, bgColor);
        }
      }

      // 按钮文本
      const char* btnText = calcButtonsScientific[row][col];
      int textWidth = calculateTextWidth(btnText);
      int textX = x + (btnWidth - textWidth) / 2;
      displayText(textX, y + 6, btnText, mainColor, (row == calcCursorY && col == calcCursorX) ? COLOR_YELLOW : COLOR_BLACK);
    }
  }
}

// =============== 计算器按钮处理函数 ===============
void JiSuanQi() {
  // 初始化计算器
  calcInput = "";
  calcResult = "0";
  calcResultSimplified = "";
  calcCursorX = 0;
  calcCursorY = 0;
  calcMode = CALC_MODE_NORMAL;

  setHanziFont(FONT_15x16);
  setAsciiFont(FONT_ASCII_8x16);
  displayCalculator();
}

// 定义角度转换函数
double my_sin(double x) {
  return sin(x * M_PI / 180.0);
}
double my_cos(double x) {
  return cos(x * M_PI / 180.0);
}
double my_tan(double x) {
  return tan(x * M_PI / 180.0);
}

// 定义明确的函数指针类型
double my_sqrt(double x) {
  return sqrt(x);
}
double my_log10(double x) {
  return log10(x);
}
double my_log(double x) {
  return log(x);
}

// 定义常量
const double PI_VAL = 3.14159265358979323846;
const double E_VAL = 2.71828182845904523536;

double evaluateExpression(String expr) {
  // 替换运算符符号
  expr.replace("÷", "/");
  expr.replace("×", "*");
  expr.replace("√", "sqrt");

  // 定义函数和常量
  te_variable vars[] = {
    {"sin", (const void*)my_sin, TE_FUNCTION1},
    {"cos", (const void*)my_cos, TE_FUNCTION1},
    {"tan", (const void*)my_tan, TE_FUNCTION1},
    {"sqrt", (const void*)my_sqrt, TE_FUNCTION1},
    {"log", (const void*)my_log10, TE_FUNCTION1},
    {"ln", (const void*)my_log, TE_FUNCTION1},
    {"pi", &PI_VAL, TE_VARIABLE},
    {"e", &E_VAL, TE_VARIABLE}
  };

  int err;
  te_expr* compiled = te_compile(expr.c_str(), vars, sizeof(vars) / sizeof(vars[0]), &err);

  if (compiled) {
    double result = te_eval(compiled);
    te_free(compiled);
    return result;
  } else {
    // 解析错误
    Serial.print("表达式解析错误，位置: ");
    Serial.println(err);
    return NAN;
  }
}

void handleCalcButton(String button) {
  if (button == "C") {
    // 清除
    calcInput = "";
    calcResult = "0";
    calcResultSimplified = "";
  } else if (button == "←") {
    // 退格
    if (calcInput.length() > 0) {
      // 处理多字节字符
      if (calcInput.endsWith("÷") || calcInput.endsWith("±") ||
          calcInput.endsWith("√") || calcInput.endsWith("sin") ||
          calcInput.endsWith("cos") || calcInput.endsWith("tan")) {
        // 这些可能是多字节或字符串，需要特殊处理
        if (calcInput.endsWith("tan")) {
          calcInput.remove(calcInput.length() - 3);
        } else if (calcInput.endsWith("sin") || calcInput.endsWith("cos")) {
          calcInput.remove(calcInput.length() - 3);
        } else {
          calcInput.remove(calcInput.length() - 1);
        }
      } else {
        calcInput.remove(calcInput.length() - 1);
      }
    }
  } else if (button == "=") {
    // 计算
    if (calcInput.length() > 0) {
      calcResultSimplified = "";

      try {
        double result = evaluateExpression(calcInput);
        if (isnan(result)) {
          calcResult = "错误";
        } else {
          // 格式化结果
          calcResult = String(result, 6);

          // 去除多余的零
          while (calcResult.endsWith("0") && calcResult.indexOf('.') != -1) {
            calcResult.remove(calcResult.length() - 1);
          }
          if (calcResult.endsWith(".")) {
            calcResult.remove(calcResult.length() - 1);
          }

          // 如果结果太小，显示0
          if (calcResult == "-0") calcResult = "0";

        }
      } catch (...) {
        calcResult = "错误";
      }
    }
  } else if (button == "±") {
    // 正负号切换
    if (calcInput.length() > 0) {
      // 如果最后是数字，在前面加负号
      char lastChar = calcInput.charAt(calcInput.length() - 1);
      if (isdigit(lastChar) || lastChar == '.') {
        calcInput += "±";
      } else {
        calcInput += "-";
      }
    } else {
      calcInput = "-";
    }
  } else if (button == "S") {
    // 切换化简显示
    showSimplified = !showSimplified;
  } else {
    // 其他按钮（数字、运算符、函数）
    calcInput += button;
  }

  displayCalculator();
}

void HuiZhiHanShu() {
  setHanziFont(FONT_15x16);
  setAsciiFont(FONT_ASCII_8x16);
  double x = 0;
  te_variable vars[] = {
    {"x", &x, TE_VARIABLE, NULL}
  };
  if (HuiTu_mode == 0) {
    tft.startWrite();
    clearScreen(COLOR_WHITE);
    displayText(10, 100, "请输入函数解析式：", COLOR_BLACK, COLOR_WHITE);
    tft.fillRect(10, 120, 220, 20, COLOR_GRAY);
    displayText(15, 120, ("y=" + BiaoDaShi).c_str(), COLOR_WHITE, COLOR_GRAY);
    for (int i = 0; i < 2; i++) {
      for (int j = 0; j < 10; j++) {
        if (i == 1 && j == 8) {
          tft.drawRect(139, 179, 40, 18, COLOR_GRAY);
        } else if (i == 1 && j == 9) {
        } else {
          tft.drawRect((j * 10 + 59), (i * 20 + 159), 10, 18, COLOR_GRAY);
        }
        displayText((j * 10 + 60), (i * 20 + 160), (HanShuHuiZhiJianPan_ShuZi[i][j]).c_str(), COLOR_BLUE, COLOR_WHITE);
      }
    }

    for (int i = 0; i < 8; i++) {
      tft.drawRect((i * 30 - 1), 199, 30, 18, COLOR_GRAY);
      displayText((i * 30), 200, HanShuHuiZhiJianPan_HanShu[i].c_str(), COLOR_BLUE, COLOR_WHITE);
    }


    if (HuiTu_y == 0 || HuiTu_y == 1) {
      if (HuiTu_x == 8 && HuiTu_y == 1) {
        tft.drawRect(139, 179, 40, 18, COLOR_GRAY);
        tft.fillRect(139, 179, 40, 18, COLOR_YELLOW);
        displayText(140, 180, "sqrt", COLOR_BLUE, COLOR_YELLOW);
      } else if (HuiTu_x == 9 && HuiTu_y == 1) {
      } else {
        tft.drawRect((HuiTu_x * 10 + 59), (HuiTu_y * 20 + 159), 10, 18, COLOR_GRAY);
        tft.fillRect((HuiTu_x * 10 + 59), (HuiTu_y * 20 + 159), 10, 18, COLOR_YELLOW);
        displayText((HuiTu_x * 10 + 60), (HuiTu_y * 20 + 160), HanShuHuiZhiJianPan_ShuZi[HuiTu_y][HuiTu_x].c_str(), COLOR_BLUE, COLOR_YELLOW);
      }
    } else if (HuiTu_y == 2) {
      tft.drawRect(((HuiTu_x % 8) * 30 - 1), 199, 40, 18, COLOR_GRAY);
      tft.fillRect(((HuiTu_x % 8) * 30 - 1), 199, 40, 18, COLOR_YELLOW);
      displayText(((HuiTu_x % 8) * 30), 200, HanShuHuiZhiJianPan_HanShu[HuiTu_x % 8].c_str(), COLOR_BLUE, COLOR_YELLOW);
    }
    tft.endWrite();
  } else if (HuiTu_mode == 1) {
    te_expr* expr1 = te_compile(BiaoDaShi.c_str(), vars, 1, 0);
    tft.startWrite();
    clearScreen(COLOR_BLACK);
    tft.drawFastHLine(0, YuanDian_y, 240, COLOR_GRAY);
    tft.drawFastVLine(YuanDian_x, 0, 240, COLOR_GRAY);//绘制坐标轴
    displayText(0, 0, BiaoDaShi.c_str(), COLOR_BLUE, COLOR_BLACK);

    int last_x = -1, last_y = -1;

    for (double i = 0; i < 240; i += 1.0) {
      x = (i - YuanDian_x) / SuoXiaoBeiShu;
      int y = round(YuanDian_y - te_eval(expr1) * SuoXiaoBeiShu);
      tft.drawPixel(i, y, COLOR_WHITE);
      if (last_x != -1 && last_y != -1 && last_y <= 240 && last_y >= 0) {
        tft.drawLine(last_x, last_y, i, y, COLOR_WHITE);
      }
      last_x = i;
      last_y = y;
    }//绘制函数图像

    for (int i = YuanDian_x; i > SuoXiaoBeiShu; i -= SuoXiaoBeiShu) {
      tft.drawFastVLine(i, YuanDian_y - 2, 5, COLOR_WHITE);
    }//绘制X轴负方向的刻度

    for (int i = YuanDian_x; i < (240 - SuoXiaoBeiShu); i += SuoXiaoBeiShu) {
      tft.drawFastVLine(i, YuanDian_y - 2, 5, COLOR_WHITE);
    }//绘制X轴正方向的刻度

    for (int i = YuanDian_y; i > SuoXiaoBeiShu; i -= SuoXiaoBeiShu) {
      tft.drawFastHLine(YuanDian_x - 2, i, 5, COLOR_WHITE);
    }//绘制y轴负方向的刻度

    for (int i = YuanDian_y; i < (240 - SuoXiaoBeiShu); i += SuoXiaoBeiShu) {
      tft.drawFastHLine(YuanDian_x - 2, i, 5, COLOR_WHITE);
    }//绘制y轴正方向的刻度

    setAsciiFont(FONT_ASCII_8x16);
    displayText(220, YuanDian_y - 20, "x", COLOR_BLUE, COLOR_BLACK);
    displayText(YuanDian_x - 20, 0, "y", COLOR_BLUE, COLOR_BLACK);//显示坐标轴名称
    displayText(YuanDian_x - 20, YuanDian_y - 20, "O", COLOR_BLUE, COLOR_BLACK);
    te_free(expr1);
    tft.endWrite();
  }
}

void AnNiuChuLi_HuiTu(int AnNiu) {
  if (AnNiu == 0) {
    //上
    if (HuiTu_mode == 0) {
      if (HuiTu_y > 0) {
        HuiTu_y = (HuiTu_y - 1) % 3;
      } else {
        HuiTu_y = 2;
      }
    } else if (HuiTu_mode == 1) {
      if (YuanDian_y > 0) {
        YuanDian_y--;
      }
    }
  } else if (AnNiu == 1) {
    if (HuiTu_mode == 0) {
      HuiTu_y = (HuiTu_y + 1) % 3;
    } else if (HuiTu_mode == 1) {
      if (YuanDian_y < 240) {
        YuanDian_y++;
      }
    }
  } else if (AnNiu == 2) {
    if (HuiTu_mode == 0) {
      if (HuiTu_x > 0) {
        HuiTu_x = (HuiTu_x - 1) % 10;
      } else {
        HuiTu_x = 9;
      }
    } else if (HuiTu_mode == 1) {
      if (YuanDian_x > 0) {
        YuanDian_x--;
      }
    }
  } else if (AnNiu == 3) {
    if (HuiTu_mode == 0) {
      HuiTu_x = (HuiTu_x + 1) % 10;
    } else if (HuiTu_mode == 1) {
      if (YuanDian_x < 240) {
        YuanDian_x++;
      }
    }
  } else if (AnNiu == 4) {
    //确定
    if (HuiTu_mode == 0) {
      if (HuiTu_x == 7 && HuiTu_y == 2) {
        if (BiaoDaShi.length() > 0) {
          BiaoDaShi.remove(BiaoDaShi.length() - 1);
        }
      } else {
        if (HuiTu_y == 0 || HuiTu_y == 1) {
          BiaoDaShi += HanShuHuiZhiJianPan_ShuZi[HuiTu_y][HuiTu_x];
        } else if (HuiTu_y == 2) {
          BiaoDaShi += HanShuHuiZhiJianPan_HanShu[HuiTu_x % 8];
        }
      }
    }
  } else if (AnNiu == 5) {
    //    长按确定
    HuiTu_mode = 1;
  }
  HuiZhiHanShu();
}

String calculateParabolaFromThreePoints(double x1, double y1, double x2, double y2, double x3, double y3) {

  // 检查分母是否为0（三点横坐标不能有重复）
  double denom = (x1 - x2) * (x1 - x3) * (x2 - x3);
  if (fabs(denom) < 1e-10) {
    return "";
  }

  // 计算a（使用正确的公式）
  double a = ((y1 - y2) * (x1 - x3) - (y1 - y3) * (x1 - x2)) / denom;

  // 计算b
  double b = (y1 - y2 - a * (x1 * x1 - x2 * x2)) / (x1 - x2);

  // 计算c
  double c = y1 - a * x1 * x1 - b * x1;

  String FanHuiZhi = String(a) + "*x^2" + (b >= 0) ? ("+" + String(b) + "*x") : String(b) + (c >= 0) ? ("+" + String(c)) : String(b);
  return FanHuiZhi;
}

//========================================扫雷相关函数=======================================
// 初始化扫雷游戏
void initMinesweeper() {
  minesweeper.cursorX = 0;
  minesweeper.cursorY = 0;
  minesweeper.state = GAME_PLAYING;
  minesweeper.initialized = false;

  // 重置所有格子
  for (int y = 0; y < minefieldHeight; y++) {
    for (int x = 0; x < minefieldWidth; x++) {
      minesweeper.cells[y][x] = CELL_HIDDEN;
      minesweeper.mines[y][x] = false;
    }
  }

  // 重置双击检测
  lastCancalPress = 0;

  Serial.println("扫雷游戏初始化完成");
}

// 简化地雷布置，不再保证第一次点击安全
void placeMines() {
  int minesPlaced = 0;

  while (minesPlaced < totalMines) {
    int x = random(minefieldWidth);
    int y = random(minefieldHeight);

    if (!minesweeper.mines[y][x]) {
      minesweeper.mines[y][x] = true;
      minesPlaced++;
    }
  }

  minesweeper.initialized = true;
  Serial.println("地雷布置完成");
}

// 计算格子周围的地雷数
int countAdjacentMines(int x, int y) {
  int count = 0;

  for (int dy = -1; dy <= 1; dy++) {
    for (int dx = -1; dx <= 1; dx++) {
      int nx = x + dx;
      int ny = y + dy;

      if (nx >= 0 && nx < minefieldWidth &&
          ny >= 0 && ny < minefieldHeight &&
          minesweeper.mines[ny][nx]) {
        count++;
      }
    }
  }

  return count;
}

// 揭开格子
void revealCell(int x, int y) {
  if (x < 0 || x >= minefieldWidth || y < 0 || y >= minefieldHeight) return;
  if (minesweeper.cells[y][x] != CELL_HIDDEN) return;

  // 如果是第一次点击，布置地雷
  if (!minesweeper.initialized) {
    placeMines();  // 不再需要传递第一次点击的位置
  }

  // 如果踩到地雷，游戏结束
  if (minesweeper.mines[y][x]) {
    minesweeper.cells[y][x] = CELL_MINE;
    minesweeper.state = GAME_LOSE;
    revealAllMines();  // 显示所有地雷
    Serial.println("游戏结束！踩到地雷！");
    return;
  }

  // 揭开当前格子
  minesweeper.cells[y][x] = CELL_REVEALED;

  // 如果周围没有地雷，自动揭开周围的格子
  int mineCount = countAdjacentMines(x, y);
  if (mineCount == 0) {
    for (int dy = -1; dy <= 1; dy++) {
      for (int dx = -1; dx <= 1; dx++) {
        if (dx != 0 || dy != 0) {
          revealCell(x + dx, y + dy);
        }
      }
    }
  }

  // 检查是否获胜
  checkWinCondition();
}

// 标记/取消标记格子
void toggleFlag(int x, int y) {
  if (minesweeper.cells[y][x] == CELL_HIDDEN) {
    minesweeper.cells[y][x] = CELL_FLAGGED;
  } else if (minesweeper.cells[y][x] == CELL_FLAGGED) {
    minesweeper.cells[y][x] = CELL_HIDDEN;
  }
}

// 检查获胜条件
void checkWinCondition() {
  int hiddenCount = 0;

  for (int y = 0; y < minefieldHeight; y++) {
    for (int x = 0; x < minefieldWidth; x++) {
      if (minesweeper.cells[y][x] == CELL_HIDDEN && !minesweeper.mines[y][x]) {
        hiddenCount++;
      }
    }
  }

  if (hiddenCount == 0) {
    minesweeper.state = GAME_WIN;
    Serial.println("恭喜获胜！");
  }
}

// 在游戏结束时显示所有地雷
void revealAllMines() {
  for (int y = 0; y < minefieldHeight; y++) {
    for (int x = 0; x < minefieldWidth; x++) {
      if (minesweeper.mines[y][x] && minesweeper.cells[y][x] != CELL_MINE) {
        minesweeper.cells[y][x] = CELL_REVEALED;
      }
    }
  }
}

// 显示扫雷游戏界面
void showMinesweeper() {
  tft.startWrite();
  clearScreen(COLOR_BLACK);
  setHanziFont(FONT_15x16);
  setAsciiFont(FONT_ASCII_8x16);
  displayText(0, 0, "扫雷", mainColor, COLOR_BLACK);
  // 显示游戏状态和剩余地雷数
  switch (minesweeper.state) {
    case GAME_PLAYING:
      displayText(40, 0, "游戏中", mainColor, COLOR_BLACK);
      break;
    case GAME_WIN:
      displayText(40, 0, "获胜！", mainColor, COLOR_BLACK);
      break;
    case GAME_LOSE:
      displayText(40, 0, "失败！", mainColor, COLOR_BLACK);
      break;
  }

  // 显示剩余地雷数
  int flaggedCount = 0;
  for (int y = 0; y < minefieldHeight; y++) {
    for (int x = 0; x < minefieldWidth; x++) {
      if (minesweeper.cells[y][x] == CELL_FLAGGED) {
        flaggedCount++;
      }
    }
  }
  displayText(100, 0, ("雷:" + String(totalMines - flaggedCount)).c_str(), mainColor, COLOR_BLACK);
  // 绘制游戏网格 (8x8, 每个格子8x8像素)
  for (int y = 0; y < minefieldHeight; y++) {
    for (int x = 0; x < minefieldWidth; x++) {
      int screenX = x * 20 + 40;
      int screenY = y * 20 + 40;

      // 根据格子状态显示
      switch (minesweeper.cells[y][x]) {
        case CELL_HIDDEN:
          // 未探索的格子 - 实心正方形
          tft.fillRect(screenX, screenY, 19, 19, mainColor);
          break;

        case CELL_REVEALED:
          if (minesweeper.mines[y][x]) {
            // 地雷
            tft.drawRect(screenX, screenY, 19, 19, mainColor);  // 空心边框
            drawIconScaled((screenX + 1), (screenY + 1), ICON_MINE, 0.5, COLOR_BLUE, COLOR_BLACK);
          } else {
            // 数字或空白 - 空心正方形
            tft.drawRect(screenX, screenY, 19, 19, mainColor);  // 空心边框
            int mineCount = countAdjacentMines(x, y);
            if (mineCount > 0) {
              displayText((screenX + 5), (screenY + 1), String(mineCount).c_str(), COLOR_BLUE, COLOR_BLACK);
            }
            // 如果是0，就只显示空心正方形，不显示数字
          }
          break;

        case CELL_FLAGGED:
          tft.fillRect(screenX, screenY, 19, 19, COLOR_WHITE);  // 实心边框
          drawIconScaled((screenX + 1), (screenY + 1), ICON_FLAG, 0.5, mainColor, COLOR_WHITE);
          break;

        case CELL_MINE:
          // 爆炸的地雷 - 特殊显示
          tft.fillRect(screenX, screenY, 19, 19, COLOR_RED);  // 空心边框
          drawIconScaled((screenX + 1), (screenY + 1), ICON_MINE, 0.5, COLOR_BLACK, COLOR_RED);
          break;
      }

      // 绘制光标（在格子周围画框）
      if (x == minesweeper.cursorX && y == minesweeper.cursorY) {
        tft.drawRect(screenX - 1, screenY - 1, 21, 21, COLOR_GREEN);
      }
    }
  }
  tft.endWrite();
}

//===================================电子书相关函数=====================================================
/**
   从 startPos 开始读取最多 maxLines 行，填充到 outPageText，
   通过 nextPos 返回实际结束位置（下一页起始），返回值是本页读取的字节数。
*/
long readPlainPageSmart(File &file, long startPos, String &outPageText, long &nextPos, int maxLines = PAGE_LINES) {
  setHanziFont(FONT_24x24);
  setAsciiFont(FONT_ASCII_12x24);
  file.seek(startPos);
  outPageText = "";
  int currentLine = 0;
  int currentWidth = 0;
  long bytesRead = 0;

  int spaceWidth = calculateTextWidth(" ");
  int tabWidth = spaceWidth * 4;

  while (file.available() && currentLine < maxLines) {
    long charStart = file.position();

    uint8_t firstByte = file.read();
    int charLen = getUTF8CharLen(firstByte);
    char charBuf[5] = {0};
    charBuf[0] = firstByte;
    for (int i = 1; i < charLen; i++) {
      if (file.available()) {
        charBuf[i] = file.read();
      } else break;
    }
    bytesRead += (file.position() - charStart);

    String ch = String(charBuf);

    if (ch == "\n") {
      currentLine++;
      if (currentLine >= maxLines) {
        file.seek(charStart);
        bytesRead -= charLen;
        break;
      }
      outPageText += ch;
      currentWidth = 0;
      continue;
    }

    int charWidth;
    if (ch == "\t") {
      charWidth = tabWidth;
    } else {
      charWidth = calculateTextWidth(ch.c_str());
    }

    if (currentWidth + charWidth > EFFECTIVE_WIDTH) {
      currentLine++;
      if (currentLine >= maxLines) {
        file.seek(charStart);
        bytesRead -= charLen;
        break;
      }
      outPageText += "\n";
      outPageText += ch;
      currentWidth = charWidth;
    } else {
      outPageText += ch;
      currentWidth += charWidth;
    }
  }

  nextPos = file.position();
  return bytesRead;
}

// 获取父路径
String getParentPath(String path) {
  if (path == "/") return "/";

  // 移除末尾的斜杠（如果有）
  if (path.endsWith("/")) {
    path = path.substring(0, path.length() - 1);
  }

  int lastSlash = path.lastIndexOf('/');
  if (lastSlash == 0) return "/";

  if (lastSlash == -1) return "/";

  return path.substring(0, lastSlash);
}

// 修复扫描函数，确保路径正确处理
void scanEbookFiles(File dir, String basePath = "", bool recursive = false) {
  if (basePath == "") {
    basePath = "/";
  }

  // 确保basePath以/结尾
  if (!basePath.endsWith("/")) {
    basePath += "/";
  }

  while (File entry = dir.openNextFile()) {
    if (ebookEntryCount >= 100) break;

    String fileName = entry.name();

    // 跳过系统文件和索引文件
    if (fileName.startsWith(".") ||
        fileName.equalsIgnoreCase("System Volume Information") ||
        fileName.equalsIgnoreCase("index.htm") ||
        fileName.equalsIgnoreCase("index.html")) {
      entry.close();
      continue;
    }

    // 跳过当前目录和父目录的表示
    if (fileName == "." || fileName == "..") {
      entry.close();
      continue;
    }

    // 构建完整路径
    String fullPath = basePath + fileName;

    // 规范化路径（移除双斜杠）
    fullPath.replace("//", "/");

    ebookEntries[ebookEntryCount].name = fileName;
    ebookEntries[ebookEntryCount].fullPath = fullPath;
    ebookEntries[ebookEntryCount].isDirectory = entry.isDirectory();
    ebookEntryCount++;

    Serial.print("找到: ");
    Serial.print(entry.isDirectory() ? "[目录] " : "[文件] ");
    Serial.println(fullPath);

    entry.close();


  }
}

// 浏览指定路径的电子书文件
void browseEbookPath(String path) {
  ebookEntryCount = 0;
  currentEbookPath = path;
  selectedEbook = 0; // 重置选择到第一个条目

  Serial.print("浏览电子书路径: ");
  Serial.println(path);

  File dir = SD.open(path);
  if (!dir || !dir.isDirectory()) {
    Serial.println("无法打开目录");
    if (dir) dir.close();
    return;
  }

  // 扫描目录内容
  scanEbookFiles(dir, path, false);
  dir.close();

  Serial.print("找到 ");
  Serial.print(ebookEntryCount);
  Serial.println(" 个条目");
}

void listTextFiles() {
  ebookFileCount = 0;
  Serial.println("开始扫描电子书文件...");

  // 优先扫描 /ebooks 文件夹
  if (SD.exists("/ebooks")) {
    File ebooksDir = SD.open("/ebooks");
    if (ebooksDir) {
      Serial.println("扫描 /ebooks 文件夹");
      scanEbookFiles(ebooksDir, "/ebooks");
      ebooksDir.close();
    }
  }

  // 如果没有找到电子书，扫描根目录
  if (ebookFileCount == 0) {
    Serial.println("在 /ebooks 文件夹未找到电子书，扫描根目录");
    File root = SD.open("/");
    if (root) {
      scanEbookFiles(root, ""); // 根目录不需要基础路径
      root.close();
    }
  }

  Serial.print("总共找到 ");
  Serial.print(ebookFileCount);
  Serial.println(" 个电子书文件");
}

void initSDCard() {
  SPI.begin(SD_SCK, SD_MISO, SD_MOSI);

  if (!SD.begin(SD_CS)) {
    Serial.println("SD卡初始化失败!");
    QiYongXinGaiDong = false;
    return;
  }

  Serial.println("SD卡初始化成功");
  uint64_t cardSize = SD.cardSize() / (1024 * 1024);
  Serial.println("SD卡大小: " + String(cardSize));

  browseEbookPath("/");
  delay(1);
  browseMusicPath("/");
  delay(1);
  browseImagePath("/");
}

// 电子书列表显示函数,支持文件夹
void showEbookList() {
  tft.startWrite();
  clearScreen(COLOR_BLACK);
  setHanziFont(FONT_24x24);
  setAsciiFont(FONT_ASCII_12x24);
  String pathDisplay = "电子书:" + currentEbookPath;
  if (pathDisplay.length() > 21) {
    pathDisplay = pathDisplay.substring(0, 21);
  }
  displayText(0, 0, pathDisplay.c_str(), mainColor, COLOR_BLACK);

  // 显示文件列表 - 修复显示逻辑
  int startIndex = 0;
  if (ebookEntryCount > 4) {
    // 如果条目超过4个，实现滚动
    startIndex = min(max(0, selectedEbook - 1), ebookEntryCount - 4);
  }

  for (int i = 0; i < min(4, ebookEntryCount); i++) {
    int idx = startIndex + i;
    if (idx >= ebookEntryCount) break;

    // 显示选中标记
    if (idx == selectedEbook) {
      displayText(2, 50 + i * 30, ">", mainColor, COLOR_BLACK);
    } else {
      //啥也不用绘制
    }

    // 显示条目名称
    String displayName = ebookEntries[idx].name;
    if (ebookEntries[idx].isDirectory) {
      displayName = "[D]" + displayName;
    } else {
      displayName = "[F]" + displayName;
    }

    // 截取文件名以适应屏幕
    if (displayName.length() > 25) {
      displayName = displayName.substring(0, 25);
    }
    displayText(30, 50 + i * 30, displayName.c_str(), mainColor, COLOR_BLACK);
  }

  // 在列表末尾添加“新建文件”项（始终显示在第5个位置，如果屏幕有空间）
  int newFileY = 50 + min(4, ebookEntryCount) * 30;
  if (newFileY <= 200) { // 确保在屏幕内
    if (selectedEbook == ebookEntryCount) { // 选中新建文件
      displayText(2, newFileY, ">", COLOR_BLUE, COLOR_BLACK);
    }
    displayText(30, newFileY, "+ 新建文件", COLOR_GREEN, COLOR_BLACK);
  }

  // 显示滚动指示器（如果有更多项目）
  if (ebookEntryCount > 4) {
    displayText(0, 200, "...", mainColor, COLOR_BLACK);
  }
  tft.endWrite();
}

void loadEbookProgress(String filename) {
  String progressFile = "/progress/" + String(stringHash(filename)) + ".pos";

  if (SD.exists(progressFile)) {
    File file = SD.open(progressFile, FILE_READ);
    if (file) {
      String savedPos = "";
      while (file.available()) {
        savedPos += (char)file.read();
      }
      file.close();

      ebookPosition = savedPos.toInt();
      Serial.print("从SD卡加载进度: ");
      Serial.println(ebookPosition);
    } else {
      Serial.println("无法打开进度文件");
      ebookPosition = 0;
    }
  } else {
    Serial.println("进度文件不存在，从头开始阅读");
    ebookPosition = 0;
  }
}

bool fileExists(String filename) {
  if (!filename.startsWith("/")) {
    filename = "/" + filename;
  }

  // 检查文件是否存在且不是文件夹
  if (SD.exists(filename)) {
    File file = SD.open(filename);
    bool isFile = !file.isDirectory();
    file.close();
    return isFile;
  }
  return false;
}

void openEbook(String filename) {
  Serial.print("尝试打开文件: ");
  Serial.println(filename);

  // 确保文件路径正确
  if (!filename.startsWith("/")) {
    filename = "/" + filename;
  }

  if (!fileExists(filename)) {
    Serial.print("文件不存在: ");
    Serial.println(filename);
    return;
  }

  // 检查是否是文件夹
  File file = SD.open(filename);
  if (file.isDirectory()) {
    Serial.println("选中的是文件夹，不支持打开");
    file.close();
    return;
  }
  file.close();

  currentEbookName = filename;
  currentEbookFullPath = filename;   // 新增：保存完整路径
  currentEbook = SD.open(filename);

  if (!currentEbook) {
    Serial.println("无法打开文件");
    return;
  }

  Serial.println("文件打开成功");
  Serial.print("文件大小: ");
  Serial.println(currentEbook.size());

  // 加载阅读进度
  loadEbookProgress(filename);

  isRichText = filename.endsWith(".rich") || filename.endsWith(".RICH");
  // 加载进度后，根据模式读取第一页
  if (isRichText) {
    // 富文本模式
    richPageStartPos = ebookPosition;
    readRichPage(currentEbook, richPageStartPos, 240);
    showRichPage(0);
  } else {
    // 普通文本模式
    currentPageStartPos = ebookPosition;  // ebookPosition 是进度
    String pageText;
    long nextPos;
    currentPageSize = readPlainPageSmart(currentEbook, currentPageStartPos, pageText, nextPos, PAGE_LINES);
    currentPageText = pageText;
    showEbookPageSimple();
    prevPageSize = currentPageSize;  // 初始化上一页大小
  }
}

void saveEbookProgress() {
  if (currentEbook) {
    // 在SD卡上创建进度目录（如果不存在）
    if (!SD.exists("/progress")) {
      SD.mkdir("/progress");
      Serial.println("在SD卡上创建进度目录");
    }

    // 保存进度到SD卡
    String progressFile = "/progress/" + String(stringHash(currentEbookName)) + ".pos";
    File file = SD.open(progressFile, FILE_WRITE);

    if (file) {
      file.print(ebookPosition);
      file.close();
      Serial.print("进度已保存到SD卡: ");
      Serial.println(ebookPosition);
    } else {
      Serial.println("无法在SD卡上保存进度");
    }
  }
}

void loadEbookPageSimple() {
  currentEbook.seek(ebookPosition);
  currentPageText = "";

  int charsRead = 0;

  // 读取固定数量的字符
  while (currentEbook.available() && charsRead < charsPerPage) {
    char c = currentEbook.read();
    currentPageText += c;
    charsRead++;
  }

  // 更新位置
  //ebookPosition = currentEbook.position();

  Serial.print("从位置 ");
  Serial.print(ebookPosition - charsRead);
  Serial.print(" 读取了 ");
  Serial.print(charsRead);
  Serial.println(" 字符");
}

// 简化的显示函数
void showEbookPageSimple() {
  tft.startWrite();
  clearScreen(COLOR_BLACK);
  setHanziFont(FONT_24x24);
  setAsciiFont(FONT_ASCII_12x24);
  setAutoWrap(true);
  displayText(0, 0, currentPageText.c_str(), mainColor, COLOR_BLACK);
  setAutoWrap(false);
  tft.endWrite();
}

void nextPagePlain() {
  if (!currentEbook.available()) return;

  // 计算下一页起始位置（基于当前页大小 * 重叠系数）
  long nextStart = currentPageStartPos + (long)(currentPageSize * OVERLAP_RATIO);
  if (nextStart < 0) nextStart = 0;
  if (nextStart >= currentEbook.size()) {
    // 如果已接近文件尾，尝试从当前位置直接读取一页（减少空白）
    nextStart = currentPageStartPos;
  }

  String pageText;
  long actualNextPos;
  long newSize = readPlainPageSmart(currentEbook, nextStart, pageText, actualNextPos, PAGE_LINES);

  if (newSize > 0) {
    prevPageSize = currentPageSize;
    currentPageStartPos = nextStart;
    currentPageSize = newSize;
    currentPageText = pageText;
    showEbookPageSimple();
  }
  ebookPosition = currentPageStartPos;
}

void prevPagePlain() {
  if (currentPageStartPos == 0) return;

  // 计算上一页起始位置（基于上一页大小 * 重叠系数）
  long prevStart = currentPageStartPos - (long)(prevPageSize * OVERLAP_RATIO);
  if (prevStart < 0) prevStart = 0;

  String pageText;
  long actualNextPos;
  long newSize = readPlainPageSmart(currentEbook, prevStart, pageText, actualNextPos, PAGE_LINES);

  if (newSize > 0) {
    // 注意：这里将当前页大小作为新的“上一页大小”存入，供下次使用
    prevPageSize = currentPageSize;
    currentPageStartPos = prevStart;
    currentPageSize = newSize;
    currentPageText = pageText;
    showEbookPageSimple();
  }
  ebookPosition = currentPageStartPos;
}

// 根据字体类型获取行高（像素）
int getFontHeight(FontType font) {
  switch (font) {
    case FONT_11x12:  return 12;
    case FONT_15x16:  return 16;
    case FONT_24x24:  return 24;
    case FONT_32x32:  return 32;
    default:           return 16;
  }
}

// 解析颜色名称（如 "red"）为对应的颜色值
uint16_t parseColorName(String name) {
  name.toLowerCase();
  if (name == "red")     return COLOR_RED;
  if (name == "green")   return COLOR_GREEN;
  if (name == "blue")    return COLOR_BLUE;
  if (name == "yellow")  return COLOR_YELLOW;
  if (name == "white")   return COLOR_WHITE;
  if (name == "cyan")    return COLOR_CYAN;
  if (name == "magenta") return COLOR_MAGENTA;
  if (name == "orange")  return COLOR_ORANGE;
  return mainColor;
}

// 解析一行样式命令，返回是否成功解析，并更新 font 和 color
bool parseStyleCommand(const String& line, FontType& font, uint16_t& color) {
  if (line.startsWith("[size:")) {
    int num = line.substring(6, line.length() - 1).toInt();
    if (num == 16) font = FONT_15x16;
    else if (num == 24) font = FONT_24x24;
    else if (num == 32) font = FONT_32x32;
    else return false;
    return true;
  }
  else if (line.startsWith("[color:")) {
    String colName = line.substring(7, line.length() - 1);
    color = parseColorName(colName);
    return true;
  }
  else if (line == "[reset]") {
    font = FONT_15x16;
    color = mainColor;
    return true;
  }
  return false;
}

long readRichPage(File &file, long startPos, int maxHeight) {
  file.seek(startPos);
  richLineCount = 0;
  int currentHeight = 0;

  FontType currentFont = FONT_15x16;
  uint16_t currentColor = mainColor;

  // 设置字体以便计算宽度
  setHanziFont(currentFont);
  setAsciiFont(FONT_ASCII_8x16);

  while (file.available() && currentHeight < maxHeight) {
    String line = file.readStringUntil('\n');
    line.trim();

    // 处理样式命令
    if (line.startsWith("[") && line.endsWith("]")) {
      FontType newFont = currentFont;
      uint16_t newColor = currentColor;
      if (parseStyleCommand(line, newFont, newColor)) {
        currentFont = newFont;
        currentColor = newColor;
        // 更新字体设置
        setHanziFont(currentFont);
        if (currentFont == FONT_11x12) setAsciiFont(FONT_ASCII_5x7);
        else if (currentFont == FONT_15x16) setAsciiFont(FONT_ASCII_8x16);
        else if (currentFont == FONT_24x24) setAsciiFont(FONT_ASCII_12x24);
        else if (currentFont == FONT_32x32) setAsciiFont(FONT_ASCII_16x32);
      }
      continue;
    }

    // 空行处理
    if (line.length() == 0) {
      int lineHeight = getFontHeight(currentFont);
      if (currentHeight + lineHeight > maxHeight) break;
      richPage[richLineCount].text = "";
      richPage[richLineCount].font = currentFont;
      richPage[richLineCount].color = currentColor;
      richLineCount++;
      currentHeight += lineHeight;
      continue;
    }

    // 普通文本行，需要按宽度拆分
    int startIdx = 0;
    int endIdx = 0;
    while (startIdx < line.length() && currentHeight < maxHeight) {
      int lineWidth = 0;
      while (endIdx < line.length()) {
        int charLen = getUTF8CharLen(line[endIdx]);
        String ch = line.substring(endIdx, endIdx + charLen);
        int charWidth = calculateTextWidth(ch.c_str());
        if (lineWidth + charWidth + 2 > EFFECTIVE_WIDTH) break;
        lineWidth += charWidth;
        lineWidth += 2;
        endIdx += charLen;
      }
      if (startIdx == endIdx) {
        endIdx = startIdx + getUTF8CharLen(line[startIdx]);
      }
      String subLine = line.substring(startIdx, endIdx);
      int lineHeight = getFontHeight(currentFont);
      if (currentHeight + lineHeight > maxHeight) {
        // 超出一页，回退文件指针
        long pos = file.position() - (line.length() - startIdx) - 1;
        file.seek(pos);
        break;
      }
      richPage[richLineCount].text = subLine;
      richPage[richLineCount].font = currentFont;
      richPage[richLineCount].color = currentColor;
      richLineCount++;
      currentHeight += lineHeight;
      startIdx = endIdx;
    }
  }

  return file.position();
}

void showRichPage(int startY) {
  tft.startWrite();
  tft.fillScreen(COLOR_BLACK);
  int y = startY;
  for (int i = 0; i < richLineCount; i++) {
    setHanziFont(richPage[i].font);
    if (richPage[i].font == FONT_11x12) setAsciiFont(FONT_ASCII_5x7);
    else if (richPage[i].font == FONT_15x16) setAsciiFont(FONT_ASCII_8x16);
    else if (richPage[i].font == FONT_24x24) setAsciiFont(FONT_ASCII_12x24);
    else if (richPage[i].font == FONT_32x32) setAsciiFont(FONT_ASCII_16x32);

    displayText(LEFT_MARGIN, y, richPage[i].text.c_str(), richPage[i].color, COLOR_BLACK);
    y += getFontHeight(richPage[i].font) + LINE_SPACING;
  }
  tft.endWrite();
}

void nextPageRich() {
  if (currentEbook.available()) {
    richPageStartPos = readRichPage(currentEbook, currentEbook.position(), 240);
    showRichPage(10);
  }
}

void prevPageRich() {
  // 简化：从头扫描（若需精确可添加缓存）
  long targetPos = 0;
  long scanPos = 0;
  currentEbook.seek(0);
  while (scanPos < richPageStartPos) {
    targetPos = scanPos;
    scanPos = readRichPage(currentEbook, scanPos, 240);
    if (scanPos >= richPageStartPos) break;
  }
  richPageStartPos = targetPos;
  currentEbook.seek(richPageStartPos);
  readRichPage(currentEbook, richPageStartPos, 240);
  showRichPage(10);
}

//=================================音乐播放相关函数===========================
//初始化音频模块
void setupAudio() {
  audio.setPinout(I2S_BCK, I2S_WS, I2S_DOUT);
  audio.setVolume(YinLiang);
  audio.setBufsize(16 * 1024, 0);
  Serial.println("MAX98357A I2S音频初始化完成");
}

// 递归扫描音乐文件
void scanMusicFiles(File dir, String basePath = "", bool recursive = false) {
  if (basePath == "") {
    basePath = "/";
  }

  // 确保basePath以/结尾
  if (!basePath.endsWith("/")) {
    basePath += "/";
  }

  while (File entry = dir.openNextFile()) {
    if (musicEntryCount >= 100) break;

    String fileName = entry.name();

    // 跳过系统文件和索引文件
    if (fileName.startsWith(".") ||
        fileName.equalsIgnoreCase("System Volume Information") ||
        fileName.equalsIgnoreCase("index.htm") ||
        fileName.equalsIgnoreCase("index.html")) {
      entry.close();
      continue;
    }

    // 跳过当前目录和父目录的表示
    if (fileName == "." || fileName == "..") {
      entry.close();
      continue;
    }

    // 构建完整路径
    String fullPath = basePath + fileName;

    // 规范化路径（移除双斜杠）
    fullPath.replace("//", "/");

    if (entry.isDirectory()) {
      // 如果是目录，添加到列表中
      musicEntries[musicEntryCount].name = fileName;
      musicEntries[musicEntryCount].fullPath = fullPath;
      musicEntries[musicEntryCount].isDirectory = true;
      musicEntryCount++;

      Serial.print("找到音乐目录: ");
      Serial.println(fullPath);

      // 如果允许递归，扫描子目录
      if (recursive) {
        scanMusicFiles(entry, fullPath, recursive);
      }
    } else {
      // 检查是否是音乐文件
      bool isMusicFile = false;
      for (int i = 0; i < musicExtCount; i++) {
        if (fileName.endsWith(musicExtensions[i])) {
          isMusicFile = true;
          break;
        }
      }

      if (isMusicFile) {
        musicEntries[musicEntryCount].name = fileName;
        musicEntries[musicEntryCount].fullPath = fullPath;
        musicEntries[musicEntryCount].isDirectory = false;
        musicEntryCount++;

        Serial.print("找到音乐文件: ");
        Serial.println(fullPath);
      }
    }

    entry.close();
  }
}

// 浏览指定路径的音乐文件
void browseMusicPath(String path) {
  musicEntryCount = 0;
  currentMusicPath = path;
  selectedMusic = 0;  // 重置选中到第一个条目

  Serial.print("浏览音乐路径: ");
  Serial.println(path);
  File dir = SD.open(path);
  if (!dir || !dir.isDirectory()) {
    if (dir) dir.close();
    return;
  }

  // 如果不是根目录，添加 ".." 返回上级
  if (path != "/") {
    musicEntries[musicEntryCount].name = "..";
    musicEntries[musicEntryCount].fullPath = getParentPath(path);
    musicEntries[musicEntryCount].isDirectory = true;
    musicEntryCount++;
  }

  // 扫描目录内容（你的 scanMusicFiles 函数需要正确处理）
  scanMusicFiles(dir, path, false);  // 假设你的扫描函数已经存在
  dir.close();
  Serial.print("找到 ");
  Serial.print(musicEntryCount);
  Serial.println(" 个条目");
}

//寻找音乐文件
void scanAllMusicFiles() {
  musicEntryCount = 0;
  Serial.println("开始扫描音乐文件...");

  // 优先扫描 /music 文件夹
  if (SD.exists("/music")) {
    File musicDir = SD.open("/music");
    if (musicDir) {
      Serial.println("扫描 /music 文件夹");
      scanMusicFiles(musicDir, "/music", true); // 递归扫描
      musicDir.close();
    }
  }

  // 如果没有找到音乐文件，扫描根目录
  if (musicEntryCount == 0) {
    Serial.println("在 /music 文件夹未找到音乐文件，扫描根目录");
    File root = SD.open("/");
    if (root) {
      scanMusicFiles(root, "", true); // 递归扫描根目录
      root.close();
    }
  }

  Serial.print("总共找到 ");
  Serial.print(musicEntryCount);
  Serial.println(" 个音乐文件");
}

//播放选中的音乐文件
void playSelectedMusic() {
  if (musicEntryCount == 0 || selectedMusic >= musicEntryCount) {
    Serial.println("没有可播放的音乐文件");
    isPlaying = false;
    return;
  }

  if (musicEntries[selectedMusic].isDirectory) {
    Serial.println("选中的是目录，不能播放");
    return;
  }

  String filePath = musicEntries[selectedMusic].fullPath;

  Serial.print("尝试播放音乐: ");
  Serial.println(filePath);

  // 停止当前播放
  audio.stopSong();
  delay(200);

  // 检查文件是否存在
  if (!SD.exists(filePath)) {
    Serial.println("音乐文件不存在: " + filePath);
    isPlaying = false;
    return;
  }

  // 开始播放新文件
  audio.connecttoSD(filePath.c_str());
  isPlaying = true;

  Serial.print("正在播放: ");
  Serial.println(musicEntries[selectedMusic].name);
}

void stopMusic() {
  audio.stopSong();
  isPlaying = false;
  Serial.println("音乐已停止");
}

void pauseResumeMusic() {
  if (isPlaying) {
    audio.pauseResume();
    isPlaying = false;
    Serial.println("暂停/继续播放");
  } else {
    audio.pauseResume();
    isPlaying = true;
    Serial.println("音乐继续播放");
  }
}

// 音乐列表显示函数，支持文件夹显示
void showMusicList() {
  tft.startWrite();
  clearScreen(COLOR_BLACK);
  setAsciiFont(FONT_ASCII_12x24);
  setHanziFont(FONT_24x24);
  // 显示标题和当前路径
  String pathDisplay = "音乐:" + currentMusicPath;
  if (pathDisplay.length() > 15) {
    pathDisplay = pathDisplay.substring(0, 15);
  }
  displayTextCenter(120, 0, pathDisplay.c_str(), mainColor, COLOR_BLACK);

  // 显示播放状态
  if (isPlaying) {
    displayText(150, 30, "●播放", mainColor, COLOR_BLACK);
  } else {
    displayText(150, 30, "■停止", mainColor, COLOR_BLACK);
  }
  setHanziFont(FONT_15x16);
  setAsciiFont(FONT_ASCII_8x16);
  // 显示文件列表
  int startIndex = 0;
  if (musicEntryCount > 4) {
    startIndex = min(max(0, selectedMusic - 1), musicEntryCount - 4);
  }

  for (int i = 0; i < min(4, musicEntryCount); i++) {
    int idx = startIndex + i;
    if (idx >= musicEntryCount) break;

    // 显示选中标记
    if (idx == selectedMusic) {
      displayText(2, 60 + i * 30, ">", mainColor, COLOR_BLACK);
    } else {
      //啥也不用绘制
    }

    // 显示条目名称
    String displayName = musicEntries[idx].name;
    if (musicEntries[idx].isDirectory) {
      displayName = "[D]" + displayName;
    } else {
      displayName = "[F]" + displayName;
    }

    // 截取文件名以适应屏幕
    if (displayName.length() > 25) {
      displayName = displayName.substring(0, 25);
    }
    displayText(30, 60 + i * 30, displayName.c_str(), mainColor, COLOR_BLACK);
  }
  tft.endWrite();
}

// 音频回调函数
void audio_info(const char *info) {
  Serial.print("audio_info: ");
  Serial.println(info);
}

// 音频结束回调，支持文件夹内的连续播放
void audio_eof_mp3(const char *info) {
  Serial.print("播放结束: ");
  Serial.println(info);
  isPlaying = false;

  if (musicModeActive && musicEntryCount > 0) {
    // 在当前文件夹内查找下一个音乐文件
    int nextIndex = (selectedMusic + 1) % musicEntryCount;
    int startIndex = nextIndex;

    while (true) {
      // 如果是音乐文件（不是文件夹），则播放
      if (!musicEntries[nextIndex].isDirectory) {
        selectedMusic = nextIndex;
        delay(500);
        isPlaying = true;
        playSelectedMusic();
        break;
      }

      // 移动到下一个
      nextIndex = (nextIndex + 1) % musicEntryCount;

      // 如果回到起点，说明没有找到可播放的文件
      if (nextIndex == startIndex) {
        Serial.println("当前文件夹没有更多音乐文件");
        break;
      }
    }
  }
}


//=============================图片显示函数==========================
void openFile(String path) {

  String ext = path.substring(path.lastIndexOf('.') + 1);
  ext.toLowerCase();

  // 支持的音频格式（根据你的 `musicExtensions` 定义）
  const char* audioExts[] = { "mp3", "wav", "aac", "flac", "ogg", "m4a", "MP3", "WAV", "AAC", "FLAC", "OGG", "M4A"};
  bool isAudio = false;
  for (int i = 0; i < 12; i++) {
    if (ext == audioExts[i]) {
      isAudio = true;
      break;
    }
  }

  if (isAudio) {
    // 1. 隐藏文件管理器
    fm.setActive(false);

    // 2. 切换到音乐播放器模式
    mode = 7;                // 你的音乐播放器 mode 值
    subMode = 0;             // 根据你的逻辑，音乐播放器可能不需要 submode，但保持清空

    // 3. 扫描文件所在目录，填充 musicEntries
    String dirPath = path.substring(0, path.lastIndexOf('/'));
    if (dirPath == "") dirPath = "/";
    browseMusicPath(dirPath);   // 你已有的函数

    // 4. 找到当前文件在列表中的索引
    for (int i = 0; i < musicEntryCount; i++) {
      if (musicEntries[i].fullPath == path) {
        selectedMusic = i;
        break;
      }
    }

    // 5. 播放音乐
    playSelectedMusic();    // 你已有的函数

    // 6. 显示音乐列表界面
    showMusicList();        // 你已有的函数
  } else if (ext == "jpg" || ext == "jpeg" || ext == "JPG" || ext == "JPEG") {
    // ---------- 图片查看器 ----------
    fm.setActive(false);                // 隐藏文件管理器
    mode = 9;                           // 切换到图片模式

    // 获取文件所在目录
    String dirPath = path.substring(0, path.lastIndexOf('/'));
    if (dirPath == "") dirPath = "/";

    // 扫描该目录下的所有图片条目（填充 imageEntries）
    browseImagePath(dirPath);

    // 找到当前文件在列表中的索引
    for (int i = 0; i < imageEntryCount; i++) {
      if (imageEntries[i].fullPath == path) {
        selectedImage = i;
        break;
      }
    }

    // 进入图片查看器
    enterImageViewer(path, selectedImage);
  } else if (ext == "mjpeg") {
    fm.setActive(false);          // 隐藏文件管理器
    mode = 10086;     // 切换到视频播放模式
    // 构造音频文件路径：将扩展名替换为 .mp3
    String audioPath = path.substring(0, path.lastIndexOf('.')) + ".mp3";
    // 如果音频文件不存在，传空字符串，startPlayback 会处理无音频的情况
    if (!SD.exists(audioPath)) {
      audioPath = "";
    }
    startPlayback(path.c_str(), audioPath.c_str());
  } else {
    // 非音频文件 → 使用电子书阅读器打开
    fm.setActive(false);
    mode = 6;               // 你的电子书模式
    subMode = 1;            // 阅读模式
    openEbook(path);        // 你已有的函数
  }
}

// 扫描图片文件
void scanImageFiles(File dir, String basePath) {
  if (!basePath.endsWith("/")) basePath += "/";

  while (File entry = dir.openNextFile()) {
    if (imageEntryCount >= MAX_IMAGE_FILES) break;

    String fileName = entry.name();

    // 跳过系统文件/文件夹
    if (fileName.startsWith(".") ||
        fileName.equalsIgnoreCase("System Volume Information")) {
      entry.close();
      continue;
    }

    String fullPath = basePath + fileName;
    fullPath.replace("//", "/");

    bool isDir = entry.isDirectory();

    // 如果是文件，检查是否为图片格式
    if (!isDir) {
      String lower = fileName;
      lower.toLowerCase();
      if (lower.endsWith(".jpg") || lower.endsWith(".jpeg") || lower.endsWith(".bmp")) {
        imageEntries[imageEntryCount].name = fileName;
        imageEntries[imageEntryCount].fullPath = fullPath;
        imageEntries[imageEntryCount].isDirectory = false;
        imageEntryCount++;
      }
    } else {
      // 是文件夹，直接加入列表（允许进入）
      imageEntries[imageEntryCount].name = fileName;
      imageEntries[imageEntryCount].fullPath = fullPath;
      imageEntries[imageEntryCount].isDirectory = true;
      imageEntryCount++;
    }

    entry.close();
  }
}

// 浏览指定路径的图片文件
void browseImagePath(String path) {
  imageEntryCount = 0;
  currentImagePath = path;
  selectedImage = 0; // 重置选中

  File dir = SD.open(path);
  if (!dir || !dir.isDirectory()) {
    if (dir) dir.close();
    return;
  }

  scanImageFiles(dir, path);
  dir.close();

  Serial.printf("找到 %d 个图片条目\n", imageEntryCount);
}

void showImageList() {
  tft.startWrite();
  clearScreen(COLOR_BLACK);
  setHanziFont(FONT_24x24);
  setAsciiFont(FONT_ASCII_12x24);

  // 显示当前路径（截取显示）
  String pathDisplay = "图片:" + currentImagePath;
  if (pathDisplay.length() > 21) pathDisplay = pathDisplay.substring(0, 21);
  displayText(0, 0, pathDisplay.c_str(), mainColor, COLOR_BLACK);

  // 计算列表起始索引（支持滚动）
  int startIndex = 0;
  if (imageEntryCount > 4) {
    startIndex = min(max(0, selectedImage - 1), imageEntryCount - 4);
  }

  for (int i = 0; i < min(4, imageEntryCount); i++) {
    int idx = startIndex + i;
    if (idx >= imageEntryCount) break;

    // 显示选中标记
    if (idx == selectedImage) {
      displayText(2, 50 + i * 30, ">", mainColor, COLOR_BLACK);
    }

    // 显示条目名称（加前缀标识文件夹/文件）
    String displayName = imageEntries[idx].name;
    if (imageEntries[idx].isDirectory) {
      displayName = "[D]" + displayName;
    } else {
      displayName = "[F]" + displayName;
    }

    if (displayName.length() > 25) displayName = displayName.substring(0, 25);
    displayText(30, 50 + i * 30, displayName.c_str(), mainColor, COLOR_BLACK);
  }

  // 显示滚动指示器
  if (imageEntryCount > 4) {
    displayText(0, 200, "...", mainColor, COLOR_BLACK);
  }
  tft.endWrite();
}

// 获取图片尺寸（通过已打开的文件）
bool getJpegSize(File &jpgFile, int &w, int &h) {
  jpgFile.seek(0);
  uint16_t uw, uh;
  JRESULT res = TJpgDec.getFsJpgSize(&uw, &uh, jpgFile);  // 直接传递 File 对象
  if (res != JDR_OK) {
    Serial.printf("getFsJpgSize 失败，错误码: %d\n", res);
    return false;
  }
  w = uw;
  h = uh;
  return true;
}

void clampImageOffset() {
  int displayW = imgOriginalWidth / scaleLevel;
  int displayH = imgOriginalHeight / scaleLevel;

  int minX = -displayW + 50;
  int maxX = 240 - 50;
  int minY = -displayH + 50;
  int maxY = 240 - 50;

  imgOffsetX = constrain(imgOffsetX, minX, maxX);
  imgOffsetY = constrain(imgOffsetY, minY, maxY);
}

// 进入图片查看模式
void enterImageViewer(String filename, int index) {
  if (!filename.startsWith("/")) filename = "/" + filename;

  File jpgFile = SD.open(filename, FILE_READ);
  if (!jpgFile) {
    Serial.println("错误：无法打开文件");
    return;
  }

  // 获取原始尺寸
  if (!getJpegSize(jpgFile, imgOriginalWidth, imgOriginalHeight)) {
    Serial.println("错误：无法获取图片尺寸");
    jpgFile.close();
    return;
  }
  jpgFile.close();

  Serial.printf("图片尺寸: %d x %d\n", imgOriginalWidth, imgOriginalHeight);

  viewingImagePath = filename;
  viewingImageIndex = index;
  scaleLevel = 2;          // 默认缩放 1/2
  imgOffsetX = 0;
  imgOffsetY = 0;
  inImageViewer = true;

  redrawImageViewer();
}

// 重绘当前图片
void redrawImageViewer() {
  if (viewingImagePath.length() == 0) return;
  clearScreen(COLOR_BLACK);

  File jpgFile = SD.open(viewingImagePath, FILE_READ);
  if (!jpgFile) {
    Serial.println("错误：无法打开图片文件进行绘制");
    displayText(10, 100, "打开图片失败", COLOR_RED, COLOR_BLACK);
    return;
  }

  // 设置缩放 (1,2,4,8)
  TJpgDec.setJpgScale(scaleLevel);

  // 使用 drawFsJpg 绘制，直接传递 File 对象
  JRESULT res = TJpgDec.drawFsJpg(imgOffsetX, imgOffsetY, jpgFile);
  if (res != JDR_OK) {
    Serial.printf("drawFsJpg 失败，错误码: %d\n", res);
    //displayText(10, 100, "图片解码失败", COLOR_RED, COLOR_BLACK);//移除该代码防止影响观感
  }

  jpgFile.close();
}

void switchToPrevImage() {
  if (imageEntryCount == 0) return;
  int newIndex = viewingImageIndex;
  do {
    newIndex = (newIndex - 1 + imageEntryCount) % imageEntryCount;
  } while (imageEntries[newIndex].isDirectory && newIndex != viewingImageIndex);
  if (imageEntries[newIndex].isDirectory) return;
  enterImageViewer(imageEntries[newIndex].fullPath, newIndex);
}

void switchToNextImage() {
  if (imageEntryCount == 0) return;
  int newIndex = viewingImageIndex;
  do {
    newIndex = (newIndex + 1) % imageEntryCount;
  } while (imageEntries[newIndex].isDirectory && newIndex != viewingImageIndex);
  if (imageEntries[newIndex].isDirectory) return;
  enterImageViewer(imageEntries[newIndex].fullPath, newIndex);
}

bool tft_output(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t* bitmap) {
  // 如果图像块超出屏幕下边界，立即终止解码
  if (y >= tft.height()) return 0;

  // 绘制当前图像块（不进行裁剪，因为已经确保 y < height）
  tft.pushImage(x, y, w, h, bitmap);
  return 1;
}

//=============================================文本编辑器功能实现===============================================================
int getUTF8CharLen(char firstByte) {
  if ((firstByte & 0x80) == 0) return 1;
  else if ((firstByte & 0xE0) == 0xC0) return 2;
  else if ((firstByte & 0xF0) == 0xE0) return 3;
  else return 1;
}

int getCharCount(const String& s) {
  int cnt = 0, i = 0, len = s.length();
  while (i < len) {
    i += getUTF8CharLen(s[i]);
    cnt++;
  }
  return cnt;
}

// 获取单个字符的像素宽度（中文15px，ASCII 8px，其他默认15）
int getCharWidth(char c) {
  unsigned char uc = (unsigned char)c;
  if (uc < 128) {
    // ASCII 可打印字符或控制字符，我们只关心可打印字符
    if (uc >= 32 && uc <= 126) return 10;
    else return 10; // 控制字符也按8处理
  } else {
    return 17; // 中文或其它UTF-8多字节字符
  }
}

// 获取字符串的像素宽度
int getStringWidth(const String& s) {
  int w = 0;
  int i = 0, len = s.length();
  while (i < len) {
    w += getCharWidth(s[i]);
    i += getUTF8CharLen(s[i]);
  }
  return w;
}

// ========================= 物理行与折行处理 =========================
// 将文本按 '\n' 拆分为物理行
std::vector<String> getPhysicalLines(const String& content) {
  std::vector<String> lines;
  int start = 0, idx;
  while ((idx = content.indexOf('\n', start)) != -1) {
    lines.push_back(content.substring(start, idx));
    start = idx + 1;
  }
  if (start <= content.length()) {
    lines.push_back(content.substring(start));
  }
  return lines;
}

// 计算一个物理行需要占用的显示行数（基于像素宽度折行）
int getDisplayLinesForPhysicalLine(const String& line) {
  if (line.length() == 0) return 1; // 空行占一行
  int width = 0;
  int lines = 1;
  int i = 0, len = line.length();
  while (i < len) {
    int step = getUTF8CharLen(line[i]);
    int charW = getCharWidth(line[i]);
    if (width + charW > MAX_LINE_WIDTH) {
      lines++;
      width = charW;
    } else {
      width += charW;
    }
    i += step;
  }
  return lines;
}

// 总显示行数
int getTotalDisplayLines() {
  auto lines = getPhysicalLines(editor.content);
  int total = 0;
  for (const auto& line : lines) {
    total += getDisplayLinesForPhysicalLine(line);
  }
  return total;
}

// 将光标模型转换为显示行和显示列（像素级别列宽转化为字符索引）
void getCursorDisplayPosition(int& displayLine, int& displayCol) {
  auto lines = getPhysicalLines(editor.content);
  int dline = 0;
  for (int pl = 0; pl < lines.size(); pl++) {
    String& line = lines[pl];
    int subLines = getDisplayLinesForPhysicalLine(line);
    if (pl == editor.physicalLine) {
      // 计算光标在第几个子行
      int width = 0;
      int sub = 0;
      int i = 0, charIdx = 0;
      int len = line.length();
      while (i < len && charIdx < editor.charInLine) {
        int step = getUTF8CharLen(line[i]);
        int charW = getCharWidth(line[i]);
        if (width + charW > MAX_LINE_WIDTH) {
          sub++;
          width = 0;
        }
        width += charW;
        charIdx++;
        i += step;
      }
      editor.subLineOffset = sub; // 更新成员的子行偏移（可选）
      displayLine = dline + sub;
      // 计算列：当前子行起始到光标位置的宽度
      int cursorX = 0;
      i = 0; charIdx = 0;
      width = 0;
      int targetSub = sub;
      int currentSub = 0;
      while (i < len && charIdx < editor.charInLine) {
        int step = getUTF8CharLen(line[i]);
        int charW = getCharWidth(line[i]);
        if (width + charW > MAX_LINE_WIDTH) {
          currentSub++;
          width = 0;
          if (currentSub > targetSub) break;
        }
        if (currentSub == targetSub) {
          cursorX += charW;
        }
        width += charW;
        charIdx++;
        i += step;
      }
      displayCol = cursorX;
      return;
    }
    dline += subLines;
  }
  displayLine = 0; displayCol = 0;
}

// 根据显示行号设置光标模型
void setCursorByDisplayLine(int targetDisplayLine) {
  auto lines = getPhysicalLines(editor.content);
  int dline = 0;
  for (int pl = 0; pl < lines.size(); pl++) {
    String& line = lines[pl];
    int subCount = getDisplayLinesForPhysicalLine(line);
    if (targetDisplayLine < dline + subCount) {
      editor.physicalLine = pl;
      int sub = targetDisplayLine - dline;
      // 累计该子行之前的宽度，找到对应的字符索引
      int width = 0, charIdx = 0;
      int i = 0, len = line.length();
      int currentSub = 0;
      while (i < len) {
        int step = getUTF8CharLen(line[i]);
        int charW = getCharWidth(line[i]);
        if (width + charW > MAX_LINE_WIDTH) {
          currentSub++;
          width = 0;
          if (currentSub > sub) break;
        }
        if (currentSub == sub) {
          if (width + charW > MAX_LINE_WIDTH) {
            // 该字符导致换行，光标放在行首
            break;
          } else {
            width += charW;
            charIdx++;
          }
        } else {
          width += charW;
        }
        i += step;
      }
      editor.charInLine = charIdx;
      return;
    }
    dline += subCount;
  }
  // 若超出，设到最后位置
  if (lines.empty()) {
    editor.physicalLine = 0;
    editor.charInLine = 0;
  } else {
    editor.physicalLine = lines.size() - 1;
    editor.charInLine = getCharCount(lines.back());
  }
}

// 确保光标可见（调整滚动）
void ensureCursorVisible() {
  int displayLine, dummy;
  getCursorDisplayPosition(displayLine, dummy);
  if (displayLine < editor.scrollDisplayLine) {
    editor.scrollDisplayLine = displayLine;
  } else if (displayLine >= editor.scrollDisplayLine + VISIBLE_LINES) {
    editor.scrollDisplayLine = displayLine - VISIBLE_LINES + 1;
  }
  if (editor.scrollDisplayLine < 0) editor.scrollDisplayLine = 0;
}

// ========================= 字节位置转换（用于修改content） =========================
// 获取物理行的起始字节位置（在 content 中）
int getPhysicalLineStartByte(int physicalLine) {
  auto lines = getPhysicalLines(editor.content);
  int bytePos = 0;
  for (int i = 0; i < physicalLine && i < lines.size(); i++) {
    bytePos += lines[i].length();
    if (i < lines.size() - 1) bytePos += 1; // '\n'
  }
  return bytePos;
}

// 根据当前光标模型获取 content 中的字节索引
int getBytePosFromCursor() {
  auto lines = getPhysicalLines(editor.content);
  if (editor.physicalLine >= lines.size()) return editor.content.length();
  int byteStart = getPhysicalLineStartByte(editor.physicalLine);
  String line = lines[editor.physicalLine];
  int byteOffset = 0, charCnt = 0;
  while (byteOffset < line.length() && charCnt < editor.charInLine) {
    byteOffset += getUTF8CharLen(line[byteOffset]);
    charCnt++;
  }
  return byteStart + byteOffset;
}

// ========================= 文本编辑操作 =========================
void insertCharAtCursor(char c) {
  int bytePos = getBytePosFromCursor();
  String before = editor.content.substring(0, bytePos);
  String after = editor.content.substring(bytePos);
  editor.content = before + String(c) + after;

  if (c == '\n') {
    editor.physicalLine++;
    editor.charInLine = 0;
  } else {
    editor.charInLine++;
  }
  ensureCursorVisible();
}

void insertStringAtCursor(const char* s) {
  int bytePos = getBytePosFromCursor();
  String before = editor.content.substring(0, bytePos);
  String after = editor.content.substring(bytePos);
  String toInsert = String(s);
  editor.content = before + toInsert + after;

  // 统计新插入的字符中 '\n' 的数量以及最后一段字符数
  int newlineCount = 0;
  int lastSegmentChars = 0;
  int i = 0, len = toInsert.length();
  while (i < len) {
    if (toInsert[i] == '\n') {
      newlineCount++;
      lastSegmentChars = 0;
    } else {
      lastSegmentChars++;
      i += getUTF8CharLen(toInsert[i]) - 1;
    }
    i++;
  }
  if (newlineCount == 0) {
    editor.charInLine += getCharCount(toInsert);
  } else {
    editor.physicalLine += newlineCount;
    editor.charInLine = lastSegmentChars;
  }
  ensureCursorVisible();
}

void deleteCharBeforeCursor() {
  if (editor.physicalLine == 0 && editor.charInLine == 0) return;

  int bytePos = getBytePosFromCursor();
  if (bytePos == 0) return;

  int prevByte = bytePos - 1;
  while (prevByte > 0 && (editor.content[prevByte] & 0xC0) == 0x80) prevByte--;
  int charLen = bytePos - prevByte;
  char deletedChar = editor.content[prevByte];

  String before = editor.content.substring(0, prevByte);
  String after = editor.content.substring(bytePos);
  editor.content = before + after;

  if (charLen == 1 && deletedChar == '\n') {
    // 删除换行符：当前物理行合并到上一行
    editor.physicalLine--;
    auto lines = getPhysicalLines(editor.content);
    if (editor.physicalLine >= 0 && editor.physicalLine < lines.size()) {
      editor.charInLine = getCharCount(lines[editor.physicalLine]);
    } else {
      editor.charInLine = 0;
    }
  } else {
    editor.charInLine--;
    if (editor.charInLine < 0) editor.charInLine = 0;
  }
  ensureCursorVisible();
}

// ========================= 光标移动 =========================
void editorCursorLeft() {
  if (editor.charInLine > 0) {
    editor.charInLine--;
  } else if (editor.physicalLine > 0) {
    editor.physicalLine--;
    auto lines = getPhysicalLines(editor.content);
    editor.charInLine = getCharCount(lines[editor.physicalLine]);
  }
  ensureCursorVisible();
}

void editorCursorRight() {
  auto lines = getPhysicalLines(editor.content);
  if (editor.physicalLine >= lines.size()) return;
  int lineLen = getCharCount(lines[editor.physicalLine]);
  if (editor.charInLine < lineLen) {
    editor.charInLine++;
  } else if (editor.physicalLine + 1 < lines.size()) {
    editor.physicalLine++;
    editor.charInLine = 0;
  }
  ensureCursorVisible();
}

void editorCursorUp() {
  int displayLine, dummy;
  getCursorDisplayPosition(displayLine, dummy);
  if (displayLine == 0) return;
  setCursorByDisplayLine(displayLine - 1);
  ensureCursorVisible();
}

void editorCursorDown() {
  int displayLine, dummy;
  getCursorDisplayPosition(displayLine, dummy);
  int total = getTotalDisplayLines();
  if (displayLine + 1 >= total) return;
  setCursorByDisplayLine(displayLine + 1);
  ensureCursorVisible();
}

// ========================= 拼音输入法 =========================
void updatePinyinCandidates() {
  if (editor.pinyin.length() == 0) {
    editor.candidateCount = 0;
    return;
  }
  editor.candidateCount = findHanziByPinyin(editor.pinyin.c_str(), editor.candidates, 20);
  if (editor.candidateCount > 0) {
    editor.candidateIndex = 0;
    editor.candidateOffset = 0;
  }
}

bool isAlphaChar(char c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

void insertHanziFromPinyin() {
  if (editor.candidateCount > 0) {
    uint16_t code = editor.candidates[editor.candidateIndex];
    char hanzi[4];
    if (getHanziByCode(code, hanzi, sizeof(hanzi))) {
      insertStringAtCursor(hanzi);
    }
  }
  editor.pinyin = "";
  editor.candidateCount = 0;
}

// ========================= 绘制文本视图 =========================
void drawEditorText() {
  setHanziFont(FONT_15x16);
  setAsciiFont(FONT_ASCII_8x16);
  setAutoWrap(false);

  auto lines = getPhysicalLines(editor.content);
  int currentDispLine = 0;
  int y = 0;
  int visibleStart = editor.scrollDisplayLine;
  int visibleEnd = visibleStart + VISIBLE_LINES;

  for (int pl = 0; pl < lines.size(); pl++) {
    String& line = lines[pl];
    // 对该物理行进行折行拆分
    std::vector<String> subLines;
    int width = 0;
    int startIdx = 0, i = 0, len = line.length();
    while (i < len) {
      int step = getUTF8CharLen(line[i]);
      int charW = getCharWidth(line[i]);
      if (width + charW > MAX_LINE_WIDTH) {
        subLines.push_back(line.substring(startIdx, i));
        startIdx = i;
        width = charW;
      } else {
        width += charW;
      }
      i += step;
    }
    if (startIdx < len) subLines.push_back(line.substring(startIdx));
    if (subLines.empty()) subLines.push_back("");

    for (int sub = 0; sub < subLines.size(); sub++) {
      if (currentDispLine >= visibleStart && currentDispLine < visibleEnd) {
        int yPos = (currentDispLine - visibleStart) * LINE_HEIGHT;
        displayText(0, yPos, subLines[sub].c_str(), mainColor, COLOR_BLACK);
      }
      currentDispLine++;
      if (currentDispLine >= visibleEnd) break;
    }
    if (currentDispLine >= visibleEnd) break;
  }

  // 绘制光标
  int cursorDispLine, cursorX;
  getCursorDisplayPosition(cursorDispLine, cursorX);
  if (cursorDispLine >= visibleStart && cursorDispLine < visibleEnd) {
    int y = (cursorDispLine - visibleStart) * LINE_HEIGHT + LINE_HEIGHT - 2; // 下划线位置
    tft.drawLine(cursorX, y, cursorX + 2, y, COLOR_RED);
    // 也可以绘制竖线
    // tft.drawFastVLine(cursorX, (cursorDispLine - visibleStart) * LINE_HEIGHT, LINE_HEIGHT, COLOR_RED);
  }

  // 底部状态栏
  String fname = editor.fileName.substring(editor.fileName.lastIndexOf('/') + 1);
  displayText(0, 220, fname.c_str(), COLOR_WHITE, COLOR_BLACK);
  displayText(160, 220, "确定:键盘", COLOR_YELLOW, COLOR_BLACK);
}

// ========================= 键盘视图 =========================
void drawEditorKeyboardGrid();  // 前向声明，后面实现（与您原有类似但调整）

void drawEditorKeyboard() {
  setHanziFont(FONT_15x16);
  setAsciiFont(FONT_ASCII_8x16);

  // 获取当前物理行内容
  auto lines = getPhysicalLines(editor.content);
  if (editor.physicalLine >= 0 && editor.physicalLine < lines.size()) {
    String currentLine = lines[editor.physicalLine];
    // 只显示行的一部分（从光标位置开始向左调整，避免超出屏幕）
    int cursorXinLine = 0;
    int i = 0, charIdx = 0;
    int len = currentLine.length();
    while (i < len && charIdx < editor.charInLine) {
      cursorXinLine += getCharWidth(currentLine[i]);
      i += getUTF8CharLen(currentLine[i]);
      charIdx++;
    }
    int startOffset = 0;
    if (cursorXinLine > MAX_LINE_WIDTH - 50) {
      // 简单处理：显示后50个像素的内容，实际可优化
      startOffset = currentLine.length() - 10;
      if (startOffset < 0) startOffset = 0;
    }
    String dispLine = currentLine.substring(startOffset);
    displayText(0, 0, dispLine.c_str(), COLOR_CYAN, COLOR_BLACK);
  }

  // 状态栏
  char posStr[30];
  sprintf(posStr, "行:%d 列:%d  %s",
          editor.physicalLine + 1, editor.charInLine + 1,
          editor.inputMode == 0 ? "英文" : "拼音");
  displayText(0, 20, posStr, COLOR_GREEN, COLOR_BLACK);

  // 拼音候选区
  if (editor.inputMode == 1 && editor.pinyin.length() > 0) {
    String pinyinStr = "拼音:" + editor.pinyin;
    displayText(0, 40, pinyinStr.c_str(), COLOR_YELLOW, COLOR_BLACK);
    int startX = 10, y = 60;
    for (int i = 0; i < 4; i++) {
      int idx = editor.candidateOffset + i;
      if (idx >= editor.candidateCount) break;
      uint16_t code = editor.candidates[idx];
      char hanzi[4];
      if (getHanziByCode(code, hanzi, sizeof(hanzi))) {
        String text = hanzi;
        if (idx == editor.candidateIndex) text = "[" + text + "]";
        displayText(startX + i * 40, y, text.c_str(), COLOR_WHITE, COLOR_BLACK);
      }
    }
  }

  drawEditorKeyboardGrid();
}

// 键盘网格（与原有几乎一致，只是确保使用全局常量）
void drawEditorKeyboardGrid() {
  const int keyWidth = 15, keyHeight = 20;
  const int startX = 10, startY = 90, keySpacing = 2;

  for (int row = 0; row < 4; row++) {
    for (int col = 0; col < 13; col++) {
      if ((row == 2 && col == 12) || (row == 3 && (col == 11 || col == 12))) continue;
      int x = startX + col * (keyWidth + keySpacing);
      int y = startY + row * (keyHeight + keySpacing);
      bool selected = (editor.kbCursorY == row && editor.kbCursorX == col);
      uint16_t bgColor = selected ? TFT_BLUE : TFT_DARKGREY;
      tft.fillRect(x, y, keyWidth, keyHeight, bgColor);
      tft.drawRect(x, y, keyWidth, keyHeight, TFT_WHITE);
      String displayStr;
      if (row == 2 && col == 11) displayStr = "⊥";
      else if (row == 3 && col == 10) displayStr = " ";
      else {
        char ch = (editor.shiftMode || editor.capsLock) ? editorKeyboardUpper[row][col] : editorKeyboard[row][col];
        if (ch != ' ') {
          displayStr = String(ch);
          if (ch == '<') displayStr = "←";
        }
      }
      if (displayStr.length()) {
        int textX = x + (keyWidth - displayStr.length() * 6) / 2;
        int textY = y + 5;
        tft.setCursor(textX, textY);
        tft.setTextColor(TFT_WHITE, bgColor);
        tft.print(displayStr);
      }
    }
  }
  // 宽回车键
  int row = 2, colStart = 11, colEnd = 12;
  int xStart = startX + colStart * (keyWidth + keySpacing);
  int xEnd = startX + colEnd * (keyWidth + keySpacing) + keyWidth;
  int y = startY + row * (keyHeight + keySpacing);
  int width = xEnd - xStart;
  bool selected = (editor.kbCursorY == row && editor.kbCursorX >= colStart && editor.kbCursorX <= colEnd);
  tft.fillRect(xStart, y, width, keyHeight, selected ? TFT_BLUE : TFT_DARKGREY);
  tft.drawRect(xStart, y, width, keyHeight, TFT_WHITE);
  displayText(xStart + (width - 8) / 2, y + 5, "回车", mainColor, COLOR_TOUMING);
  // 宽空格键
  row = 3; colStart = 10; colEnd = 12;
  xStart = startX + colStart * (keyWidth + keySpacing);
  xEnd = startX + colEnd * (keyWidth + keySpacing) + keyWidth;
  y = startY + row * (keyHeight + keySpacing);
  width = xEnd - xStart;
  selected = (editor.kbCursorY == row && editor.kbCursorX >= colStart && editor.kbCursorX <= colEnd);
  tft.fillRect(xStart, y, width, keyHeight, selected ? TFT_BLUE : TFT_DARKGREY);
  tft.drawRect(xStart, y, width, keyHeight, TFT_WHITE);
  displayText(xStart + (width - 8) / 2, y + 5, "_", mainColor, COLOR_TOUMING);
  // 功能键行
  int funcY = startY + 4 * (keyHeight + keySpacing) + 5;
  int funcKeyWidths[4] = {40, 40, 40, 40};
  int funcX = startX;
  const char* funcLabels[4] = {"Shift", "Caps", (editor.inputMode == 0) ? "中" : "英", "←"};
  for (int col = 0; col < 4; col++) {
    int x = funcX, w = funcKeyWidths[col];
    selected = (editor.kbCursorY == 4 && editor.kbCursorX == col);
    uint16_t bgColor;
    if (selected) bgColor = COLOR_BLUE;
    else {
      if (col == 0) bgColor = editor.shiftMode ? COLOR_GREEN : COLOR_DARKGRAY;
      else if (col == 1) bgColor = editor.capsLock ? COLOR_YELLOW : COLOR_DARKGRAY;
      else if (col == 2) bgColor = (editor.inputMode == 1) ? COLOR_GREEN : COLOR_DARKGRAY;
      else bgColor = COLOR_DARKGRAY;
    }
    tft.fillRect(x, funcY, w, keyHeight, bgColor);
    tft.drawRect(x, funcY, w, keyHeight, COLOR_WHITE);
    displayText(x + (w - strlen(funcLabels[col]) * 8) / 2, funcY + 5, funcLabels[col], COLOR_WHITE, bgColor);
    funcX += w + keySpacing;
  }
}

void clampCursorToValidKeys() {
  if (editor.kbCursorY == 2 && editor.kbCursorX == 12) editor.kbCursorX = 11;
  if (editor.kbCursorY == 3 && (editor.kbCursorX == 11 || editor.kbCursorX == 12)) editor.kbCursorX = 10;
}

char getEditorKeyChar(int col, int row) {
  if (row == 4) return ' ';
  if (editor.shiftMode || editor.capsLock) return editorKeyboardUpper[row][col];
  else return editorKeyboard[row][col];
}

// ========================= 键盘输入处理 =========================
void handleKeyboardConfirm() {
  if (editor.kbCursorY == 4) {
    switch (editor.kbCursorX) {
      case 0: editor.shiftMode = !editor.shiftMode; break;
      case 1: editor.capsLock = !editor.capsLock; editor.shiftMode = editor.capsLock; break;
      case 2: editor.inputMode = (editor.inputMode == 0) ? 1 : 0; editor.pinyin = ""; editor.candidateCount = 0; break;
      case 3:
        if (editor.inputMode == 1 && editor.pinyin.length() > 0) {
          editor.pinyin.remove(editor.pinyin.length() - 1);
          updatePinyinCandidates();
        } else {
          deleteCharBeforeCursor();
        }
        break;
    }
  } else {
    char key = getEditorKeyChar(editor.kbCursorX, editor.kbCursorY);
    if (editor.kbCursorY == 2 && (editor.kbCursorX == 11 || editor.kbCursorX == 12)) {
      insertCharAtCursor('\n');
    } else if (editor.kbCursorY == 3 && (editor.kbCursorX >= 10 && editor.kbCursorX <= 12)) {
      insertCharAtCursor(' ');
    } else if (key == '<') {
      if (editor.inputMode == 1 && editor.pinyin.length() > 0) {
        editor.pinyin.remove(editor.pinyin.length() - 1);
        updatePinyinCandidates();
      } else {
        deleteCharBeforeCursor();
      }
    } else if (key != ' ') {
      if (editor.inputMode == 0) {
        insertCharAtCursor(key);
      } else {
        if (isAlphaChar(key)) {
          editor.pinyin += key;
          updatePinyinCandidates();
        } else {
          insertCharAtCursor(key);
        }
      }
    }
  }
  // 自动关闭shift
  if (!editor.capsLock && editor.kbCursorY != 4) editor.shiftMode = false;
}

void handleKeyboardNormalButton(int btn, bool longPress) {
  if (longPress) {
    if (editor.inputMode == 1 && editor.candidateCount > 0) {
      switch (btn) {
        case 0: editor.candidateOffset = max(0, editor.candidateOffset - 4); break;
        case 1: if (editor.candidateOffset + 4 < editor.candidateCount) editor.candidateOffset += 4; break;
        case 2:
          if (editor.candidateIndex > 0) {
            editor.candidateIndex--;
            if (editor.candidateIndex < editor.candidateOffset) editor.candidateOffset = editor.candidateIndex;
          }
          break;
        case 3:
          if (editor.candidateIndex < editor.candidateCount - 1) {
            editor.candidateIndex++;
            if (editor.candidateIndex >= editor.candidateOffset + 4) editor.candidateOffset = editor.candidateIndex - 3;
          }
          break;
        case 4: insertHanziFromPinyin(); break;
      }
      return;
    }
    return;
  }
  // 短按移动键盘光标
  switch (btn) {
    case 0: editor.kbCursorY--; if (editor.kbCursorY < 0) editor.kbCursorY = 4; break;
    case 1: editor.kbCursorY++; if (editor.kbCursorY > 4) editor.kbCursorY = 0; break;
    case 2:
      editor.kbCursorX--;
      if (editor.kbCursorY == 4) {
        if (editor.kbCursorX < 0) editor.kbCursorX = 3;
      }
      else {
        if (editor.kbCursorX < 0) editor.kbCursorX = 12;
      }
      break;
    case 3:
      editor.kbCursorX++;
      if (editor.kbCursorY == 4) {
        if (editor.kbCursorX > 3) editor.kbCursorX = 0;
      }
      else {
        if (editor.kbCursorX > 12) editor.kbCursorX = 0;
      }
      break;
    case 4: handleKeyboardConfirm(); break;
    case 5: editor.keyboardActive = false; editor.pinyin = ""; editor.candidateCount = 0; break;
  }
  clampCursorToValidKeys();
  if (editor.kbCursorY == 4 && editor.kbCursorX > 3) editor.kbCursorX = 0;
  if (!editor.capsLock && btn != 4) editor.shiftMode = false;
}

// ========================= 主绘制入口 =========================
void drawEditor() {
  tft.startWrite();
  clearScreen(COLOR_BLACK);
  if (!editor.keyboardActive) drawEditorText();
  else drawEditorKeyboard();
  tft.endWrite();
}

// ========================= 对外接口 =========================
void initEditor(String path, String content) {
  editor.fileName = path;
  editor.content = content;
  editor.physicalLine = 0;
  editor.charInLine = 0;
  editor.scrollDisplayLine = 0;
  editor.keyboardActive = false;
  editor.kbCursorX = editor.kbCursorY = 0;
  editor.shiftMode = false;
  editor.capsLock = false;
  editor.inputMode = 0;
  editor.pinyin = "";
  editor.candidateCount = 0;
  mode = 10;  // 确保您的全局 mode 变量存在
  drawEditor();
}

void saveEditorFile() {
  File f = SD.open(editor.fileName, FILE_WRITE);
  if (f) {
    f.print(editor.content);
    f.close();
    Serial.println("文件已保存");
  } else {
    Serial.println("保存失败");
  }
}

void exitEditor() {
  mode = 6;   // 返回电子书模式，您可修改为您的实际模式
  subMode = 0;
  browseEbookPath(currentEbookPath);
  showEbookList();
}

void handleEditorButton(int btn, bool longPress) {
  if (!editor.keyboardActive) {
    if (longPress) {
      if (btn == 4) {
        saveEditorFile();
        exitEditor();
      }
      else if (btn == 5) {
        exitEditor();
      }
    } else {
      switch (btn) {
        case 0: editorCursorUp(); break;
        case 1: editorCursorDown(); break;
        case 2: editorCursorLeft(); break;
        case 3: editorCursorRight(); break;
        case 4:
          editor.keyboardActive = true;
          editor.kbCursorX = editor.kbCursorY = 0;
          editor.shiftMode = false;
          editor.capsLock = false;
          editor.pinyin = "";
          editor.candidateCount = 0;
          break;
        case 5: exitEditor(); break;
      }
    }
  } else {
    handleKeyboardNormalButton(btn, longPress);
  }
  drawEditor();
}

void startNewFile() {
  String base = "/新建文本文档";
  int num = 1;
  String path;
  do {
    path = base + String(num) + ".txt";
    num++;
  } while (SD.exists(path));
  File f = SD.open(path, FILE_WRITE);
  if (f) {
    f.close();
    initEditor(path, "");
  } else {
    Serial.println("新建文件失败");
  }
}

bool ShiFouZhengChang() {
  int ADCZhi = analogRead(JIAOYAN);
  if (ADCZhi >= 1500 && ADCZhi <= 2500) {
    return true;
  } else {
    return false;
  }
}

// ========== Lua 包装函数 ==========
static int l_clearScreen(lua_State *L) {
  int bgColor = luaL_checkinteger(L, 1);
  clearScreen((uint16_t)bgColor);
  return 0;
}

static int l_displayText(lua_State *L) {
  int x = luaL_checkinteger(L, 1);
  int y = luaL_checkinteger(L, 2);
  const char *text = luaL_checkstring(L, 3);
  int color = luaL_checkinteger(L, 4);
  int bgColor = luaL_checkinteger(L, 5);
  displayText(x, y, text, (uint16_t)color, (uint16_t)bgColor);
  return 0;
}

static int l_setHanziFont(lua_State *L) {
  int font = luaL_checkinteger(L, 1);
  setHanziFont((FontType)font);
  return 0;
}

static int l_setAsciiFont(lua_State *L) {
  int font = luaL_checkinteger(L, 1);
  setAsciiFont((FontType)font);
  return 0;
}

static int l_delay(lua_State *L) {
  int ms = luaL_checkinteger(L, 1);
  delay(ms);
  return 0;
}

static int l_digitalRead(lua_State *L) {
  // 从 Lua 栈获取第一个参数（引脚号）
  int pin = luaL_checkinteger(L, 1);

  // 调用 Arduino 的 digitalRead 函数
  int value = digitalRead(pin);

  // 将结果（0 或 1）压入 Lua 栈
  lua_pushinteger(L, value);

  // 返回一个值
  return 1;
}

static int l_millis(lua_State *L) {
  // 调用 Arduino 的 millis()，返回 unsigned long
  unsigned long ms = millis();

  // 将结果压入栈（Lua number 可以容纳 32 位整数）
  lua_pushinteger(L, ms);

  // 返回一个值
  return 1;
}

static int l_tft_fillScreen(lua_State *L) {
  TFT_eSPI **ud = (TFT_eSPI**)luaL_checkudata(L, 1, "TFT_eSPI");
  TFT_eSPI *tft = *ud;
  int color = luaL_checkinteger(L, 2);
  tft->fillScreen(color);
  return 0;
}

static int l_tft_drawRect(lua_State *L) {
  TFT_eSPI **ud = (TFT_eSPI**)luaL_checkudata(L, 1, "TFT_eSPI");
  TFT_eSPI *tft = *ud;
  int x = luaL_checkinteger(L, 2);
  int y = luaL_checkinteger(L, 3);
  int w = luaL_checkinteger(L, 4);
  int h = luaL_checkinteger(L, 5);
  int color = luaL_checkinteger(L, 6);
  tft->drawRect(x, y, w, h, color);
  return 0;
}

static int l_tft_fillRect(lua_State *L) {
  TFT_eSPI **ud = (TFT_eSPI**)luaL_checkudata(L, 1, "TFT_eSPI");
  TFT_eSPI *tft = *ud;
  int x = luaL_checkinteger(L, 2);
  int y = luaL_checkinteger(L, 3);
  int w = luaL_checkinteger(L, 4);
  int h = luaL_checkinteger(L, 5);
  int color = luaL_checkinteger(L, 6);
  tft->fillRect(x, y, w, h, color);
  return 0;
}

static int l_tft_drawLine(lua_State *L) {
  TFT_eSPI **ud = (TFT_eSPI**)luaL_checkudata(L, 1, "TFT_eSPI");
  TFT_eSPI *tft = *ud;
  int x0 = luaL_checkinteger(L, 2);
  int y0 = luaL_checkinteger(L, 3);
  int x1 = luaL_checkinteger(L, 4);
  int y1 = luaL_checkinteger(L, 5);
  int color = luaL_checkinteger(L, 6);
  tft->drawLine(x0, y0, x1, y1, color);
  return 0;
}


void register_tft_class(lua_State *L) {
  // 创建元表
  luaL_newmetatable(L, "TFT_eSPI");

  lua_pushcfunction(L, l_tft_fillScreen);
  lua_setfield(L, -2, "fillScreen");

  lua_pushcfunction(L, l_tft_drawRect);
  lua_setfield(L, -2, "drawRect");

  lua_pushcfunction(L, l_tft_drawLine);
  lua_setfield(L, -2, "drawLine");

  lua_pushcfunction(L, l_tft_fillRect);
  lua_setfield(L, -2, "fillRect");

  // 设置 __index
  lua_pushvalue(L, -1);
  lua_setfield(L, -2, "__index");

  lua_pop(L, 1);

  // 将全局 tft 对象包装并设为全局变量
  TFT_eSPI **ud = (TFT_eSPI**)lua_newuserdata(L, sizeof(TFT_eSPI*));
  *ud = &tft;
  luaL_getmetatable(L, "TFT_eSPI");
  lua_setmetatable(L, -2);
  lua_setglobal(L, "tft");
}

void register_lua_functions(lua_State *L) {
  // 注册函数
  lua_register(L, "clearScreen", l_clearScreen);
  lua_register(L, "displayText", l_displayText);
  lua_register(L, "setHanziFont", l_setHanziFont);
  lua_register(L, "setAsciiFont", l_setAsciiFont);
  lua_register(L, "delay", l_delay);
  lua_register(L, "digitalRead", l_digitalRead);
  lua_register(L, "millis", l_millis);

  // 注册颜色常量
  lua_pushinteger(L, COLOR_BLACK);    lua_setglobal(L, "COLOR_BLACK");
  lua_pushinteger(L, COLOR_WHITE);    lua_setglobal(L, "COLOR_WHITE");
  lua_pushinteger(L, COLOR_RED);      lua_setglobal(L, "COLOR_RED");
  lua_pushinteger(L, COLOR_GREEN);    lua_setglobal(L, "COLOR_GREEN");
  lua_pushinteger(L, COLOR_BLUE);     lua_setglobal(L, "COLOR_BLUE");
  lua_pushinteger(L, COLOR_YELLOW);   lua_setglobal(L, "COLOR_YELLOW");
  lua_pushinteger(L, COLOR_CYAN);     lua_setglobal(L, "COLOR_CYAN");
  lua_pushinteger(L, COLOR_MAGENTA);  lua_setglobal(L, "COLOR_MAGENTA");

  // 注册字体常量
  lua_pushinteger(L, FONT_11x12);     lua_setglobal(L, "FONT_11x12");
  lua_pushinteger(L, FONT_15x16);     lua_setglobal(L, "FONT_15x16");
  lua_pushinteger(L, FONT_24x24);     lua_setglobal(L, "FONT_24x24");
  lua_pushinteger(L, FONT_32x32);     lua_setglobal(L, "FONT_32x32");
  lua_pushinteger(L, FONT_ASCII_5x7); lua_setglobal(L, "FONT_ASCII_5x7");
  lua_pushinteger(L, FONT_ASCII_8x16); lua_setglobal(L, "FONT_ASCII_8x16");
  lua_pushinteger(L, FONT_ASCII_12x24); lua_setglobal(L, "FONT_ASCII_12x24");
  lua_pushinteger(L, FONT_ASCII_16x32); lua_setglobal(L, "FONT_ASCII_16x32");

  lua_pushinteger(L, UP); lua_setglobal(L, "UP");
  lua_pushinteger(L, DOWN); lua_setglobal(L, "DOWN");
  lua_pushinteger(L, LEFT); lua_setglobal(L, "LEFT");
  lua_pushinteger(L, RIGHT); lua_setglobal(L, "RIGHT");
  lua_pushinteger(L, OK); lua_setglobal(L, "OK");
  lua_pushinteger(L, CANCEL); lua_setglobal(L, "CANCEL");

  register_tft_class(L);
}

// ========== 脚本浏览函数 ==========
bool isLuaFile(String fileName) {
  const char* exts[] = {".lua", ".LUA"};
  for (int i = 0; i < 2; i++) {
    if (fileName.endsWith(exts[i])) return true;
  }
  return false;
}

void scanScriptFiles(File dir, String basePath) {
  if (basePath == "") basePath = "/";
  if (!basePath.endsWith("/")) basePath += "/";

  while (File entry = dir.openNextFile()) {
    if (scriptEntryCount >= MAX_SCRIPT_ENTRIES) break;

    String fileName = entry.name();

    // 跳过系统文件和隐藏文件
    if (fileName.startsWith(".") ||
        fileName.equalsIgnoreCase("System Volume Information") ||
        fileName.equalsIgnoreCase("index.htm") ||
        fileName.equalsIgnoreCase("index.html")) {
      entry.close();
      continue;
    }
    if (fileName == "." || fileName == "..") {
      entry.close();
      continue;
    }

    String fullPath = basePath + fileName;
    fullPath.replace("//", "/");

    if (entry.isDirectory()) {
      scriptEntries[scriptEntryCount].name = fileName;
      scriptEntries[scriptEntryCount].fullPath = fullPath;
      scriptEntries[scriptEntryCount].isDirectory = true;
      scriptEntryCount++;
    } else {
      if (isLuaFile(fileName)) {
        scriptEntries[scriptEntryCount].name = fileName;
        scriptEntries[scriptEntryCount].fullPath = fullPath;
        scriptEntries[scriptEntryCount].isDirectory = false;
        scriptEntryCount++;
      }
    }
    entry.close();
  }
}

void browseScriptPath(String path) {
  scriptEntryCount = 0;
  currentScriptPath = path;
  selectedScriptIndex = 0;

  File dir = SD.open(path);
  if (!dir || !dir.isDirectory()) {
    if (dir) dir.close();
    return;
  }

  // 如果不是根目录，添加“返回上级”项
  if (path != "/") {
    scriptEntries[scriptEntryCount].name = "..";
    scriptEntries[scriptEntryCount].fullPath = getParentPath(path);  // 请确保 getParentPath 已定义
    scriptEntries[scriptEntryCount].isDirectory = true;
    scriptEntryCount++;
  }

  scanScriptFiles(dir, path);
  dir.close();
}

void showScriptList() {
  tft.startWrite();
  clearScreen(COLOR_BLACK);
  setAsciiFont(FONT_ASCII_12x24);
  setHanziFont(FONT_24x24);

  // 显示标题和路径
  String title = "脚本:" + currentScriptPath;
  if (title.length() > 15) title = title.substring(0, 15);
  displayTextCenter(120, 0, title.c_str(), mainColor, COLOR_BLACK);

  setHanziFont(FONT_15x16);
  setAsciiFont(FONT_ASCII_8x16);

  // 显示列表（最多4项，根据你的屏幕高度调整）
  int startIndex = 0;
  if (scriptEntryCount > 4) {
    startIndex = min(max(0, selectedScriptIndex - 1), scriptEntryCount - 4);
  }

  for (int i = 0; i < min(4, scriptEntryCount); i++) {
    int idx = startIndex + i;
    if (idx >= scriptEntryCount) break;

    if (idx == selectedScriptIndex) {
      displayText(2, 60 + i * 30, ">", mainColor, COLOR_BLACK);
    }

    String displayName = scriptEntries[idx].name;
    if (scriptEntries[idx].isDirectory) {
      displayName = "[D]" + displayName;
    } else {
      displayName = "[L]" + displayName;
    }
    if (displayName.length() > 25) displayName = displayName.substring(0, 25);
    displayText(30, 60 + i * 30, displayName.c_str(), mainColor, COLOR_BLACK);
  }
  tft.endWrite();
}

void runScript(String filePath) {
  if (!SD.exists(filePath)) {
    Serial.println("脚本文件不存在");
    return;
  }

  clearScreen(COLOR_BLACK);
  displayTextCenter(120, 100, "执行脚本中...", COLOR_YELLOW, COLOR_BLACK);

  File scriptFile = SD.open(filePath);
  if (!scriptFile) {
    Serial.println("无法打开脚本文件");
    return;
  }

  String scriptContent = scriptFile.readString();
  scriptFile.close();

  // 创建 Lua 状态机
  lua_State *L = luaL_newstate();
  luaL_openlibs(L);                 // 打开标准库
  register_lua_functions(L);         // 注册自定义函数

  int result = luaL_loadstring(L, scriptContent.c_str()) || lua_pcall(L, 0, 0, 0);
  if (result != LUA_OK) {
    const char *err_msg = lua_tostring(L, -1);
    Serial.printf("Lua 错误: %s\n", err_msg);
    clearScreen(COLOR_BLACK);
    displayTextCenter(120, 100, "脚本执行失败", COLOR_RED, COLOR_BLACK);
    displayTextCenter(120, 130, err_msg, COLOR_RED, COLOR_BLACK);
    delay(2000);
    lua_pop(L, 1);  // 弹出错误消息
  } else {
    Serial.println("脚本执行成功");
    clearScreen(COLOR_BLACK);
    displayTextCenter(120, 100, "执行完成", COLOR_GREEN, COLOR_BLACK);
    delay(1000);
  }

  lua_close(L);

  // 刷新列表
  browseScriptPath(currentScriptPath);
  showScriptList();
}

// 辅助函数：格式化文件大小
String formatBytes(size_t bytes) {
  if (bytes < 1024) return String(bytes) + " B";
  else if (bytes < (1024 * 1024)) return String(bytes / 1024.0, 1) + " KB";
  else if (bytes < (1024 * 1024 * 1024)) return String(bytes / 1024.0 / 1024.0, 1) + " MB";
  else return String(bytes / 1024.0 / 1024.0 / 1024.0, 1) + " GB";
}

// 获取当前目录的路径（从请求参数中获取，默认为 "/"）
String getCurrentDir() {
  if (server.hasArg("dir")) {
    String dir = server.arg("dir");
    // 防止路径攻击，确保以 '/' 开头，且不包含 '..'
    if (!dir.startsWith("/")) dir = "/" + dir;
    // 简单地去除多余的 '/'
    while (dir.indexOf("//") >= 0) dir.replace("//", "/");
    return dir;
  }
  return "/";
}

// 生成 HTML 页面
String buildHTML(String currentDir) {
  String html = "<!DOCTYPE html><html><head><meta charset='UTF-8'>";
  html += "<title>SD Card Manager</title>";
  html += "<style>";
  html += "body{font-family:Arial;margin:20px;}";
  html += "table{border-collapse:collapse;width:100%;}";
  html += "th,td{padding:8px;text-align:left;border-bottom:1px solid #ddd;}";
  html += "tr:hover{background-color:#f5f5f5;}";
  html += ".upload-form, .create-folder-form{margin-bottom:10px;}";
  html += ".current-dir{background:#f0f0f0;padding:8px;border-radius:4px;margin:10px 0;}";
  html += "a{text-decoration:none;color:#0366d6;}";
  html += ".folder{font-weight:bold;}";
  html += "form{display:inline;}";
  html += "</style>";
  html += "</head><body>";
  html += "<h1>SD Card File Manager</h1>";

  // 显示当前路径
  html += "<div class='current-dir'>Current directory: <strong>" + currentDir + "</strong></div>";

  // 上传表单（包含当前目录隐藏字段）
  html += "<div class='upload-form'>";
  html += "<form method='POST' action='/upload' enctype='multipart/form-data'>";
  html += "<input type='hidden' name='dir' value='" + currentDir + "'>";
  html += "<input type='file' name='file' required>";
  html += "<input type='submit' value='Upload to this directory'>";
  html += "</form>";
  html += "</div>";

  // 新建文件夹表单
  html += "<div class='create-folder-form'>";
  html += "<form method='POST' action='/mkdir'>";
  html += "<input type='hidden' name='dir' value='" + currentDir + "'>";
  html += "<input type='text' name='folderName' placeholder='New folder name' required>";
  html += "<input type='submit' value='Create Folder'>";
  html += "</form>";
  html += "</div>";

  // 打开当前目录
  File dir = SD.open(currentDir);
  if (!dir || !dir.isDirectory()) {
    html += "<p>Failed to open directory.</p>";
    return html + "</body></html>";
  }

  html += "<table>";
  html += "<tr><th>Name</th><th>Size</th><th>Actions</th></tr>";

  // 如果不是根目录，显示返回上一级链接（没有删除按钮）
  if (currentDir != "/") {
    String parentDir = currentDir.substring(0, currentDir.lastIndexOf('/'));
    if (parentDir == "") parentDir = "/";
    html += "<tr>";
    html += "<td colspan='3'><a href='/?dir=" + parentDir + "' class='folder'>..</a> (Parent directory)</td>";
    html += "</tr>";
  }

  File entry = dir.openNextFile();
  while (entry) {
    String entryName = String(entry.name());
    // 提取文件名（去掉路径前缀）
    if (entryName.startsWith(currentDir)) {
      entryName = entryName.substring(currentDir.length());
    }
    if (entryName.startsWith("/")) entryName = entryName.substring(1);

    if (entry.isDirectory()) {
      // 文件夹：显示名称，点击可进入
      html += "<tr>";
      html += "<td><a href='/?dir=" + currentDir + (currentDir.endsWith("/") ? "" : "/") + entryName + "' class='folder'>" + entryName + "/</a></td>";
      html += "<td>--</td>";
      html += "<td>";
      // 删除文件夹按钮（注意：这里不需要重复隐藏dir，因为路径已经包含在表单中）
      html += "<form method='POST' action='/rmdir' onsubmit='return confirm(\"Delete this folder and ALL its contents?\");'>";
      html += "<input type='hidden' name='dir' value='" + currentDir + "'>";
      html += "<input type='hidden' name='folderName' value='" + entryName + "'>";
      html += "<input type='submit' value='Delete'>";
      html += "</form>";
      html += "</td>";
      html += "</tr>";
    } else {
      // 文件
      html += "<tr>";
      html += "<td>" + entryName + "</td>";
      html += "<td>" + formatBytes(entry.size()) + "</td>";
      html += "<td>";
      // 下载链接
      html += "<a href='/download?dir=" + currentDir + "&file=" + entryName + "'>Download</a> | ";
      // 删除文件表单
      html += "<form method='POST' action='/delete' onsubmit='return confirm(\"Delete this file?\");'>";
      html += "<input type='hidden' name='dir' value='" + currentDir + "'>";
      html += "<input type='hidden' name='file' value='" + entryName + "'>";
      html += "<input type='submit' value='Delete'>";
      html += "</form>";
      html += "</td>";
      html += "</tr>";
    }
    entry = dir.openNextFile();
  }
  dir.close();

  html += "</table>";
  html += "</body></html>";
  return html;
}

// 根路径：显示文件列表（需要认证）
void handleRoot() {
  if (!server.authenticate(http_username, http_password)) {
    return server.requestAuthentication();
  }
  String currentDir = getCurrentDir();
  server.send(200, "text/html", buildHTML(currentDir));
}

// 处理文件上传（需要认证）
void handleUpload() {
  if (!server.authenticate(http_username, http_password)) {
    return server.requestAuthentication();
  }

  HTTPUpload& upload = server.upload();
  static File uploadFile;
  static String uploadDir;

  if (upload.status == UPLOAD_FILE_START) {
    uploadDir = server.arg("dir");  // 获取当前目录参数
    if (uploadDir.length() == 0) uploadDir = "/";
    String filename = upload.filename;
    if (filename.length() == 0) {
      server.send(500, "text/plain", "No file name");
      return;
    }
    // 构建完整路径：目录 + 文件名
    String fullPath = uploadDir;
    if (!fullPath.endsWith("/")) fullPath += "/";
    fullPath += filename;
    // 创建文件
    uploadFile = SD.open(fullPath, FILE_WRITE);
    if (!uploadFile) {
      server.send(500, "text/plain", "Failed to create file on SD");
      return;
    }
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (uploadFile) {
      uploadFile.write(upload.buf, upload.currentSize);
    }
  } else if (upload.status == UPLOAD_FILE_END) {
    if (uploadFile) {
      uploadFile.close();
      // 重定向回原来的目录
      server.sendHeader("Location", "/?dir=" + uploadDir);
      server.send(303);
    } else {
      server.send(500, "text/plain", "Upload failed");
    }
  }
}

// 处理文件下载（需要认证）
void handleDownload() {
  if (!server.authenticate(http_username, http_password)) {
    return server.requestAuthentication();
  }
  if (!server.hasArg("file") || !server.hasArg("dir")) {
    server.send(400, "text/plain", "Missing parameters");
    return;
  }
  String dir = server.arg("dir");
  String file = server.arg("file");
  String fullPath = dir;
  if (!fullPath.endsWith("/")) fullPath += "/";
  fullPath += file;

  File f = SD.open(fullPath);
  if (!f || f.isDirectory()) {
    server.send(404, "text/plain", "File not found");
    return;
  }

  // 添加 Content-Disposition 头部，指定下载文件名（保留原始文件名）
  String contentDisposition = "attachment; filename=\"" + file + "\"";
  server.sendHeader("Content-Disposition", contentDisposition);
  server.streamFile(f, "application/octet-stream");
  f.close();
}

// 处理文件删除（需要认证）
void handleDelete() {
  if (!server.authenticate(http_username, http_password)) {
    return server.requestAuthentication();
  }
  if (!server.hasArg("file") || !server.hasArg("dir")) {
    server.send(400, "text/plain", "Missing parameters");
    return;
  }
  String dir = server.arg("dir");
  String file = server.arg("file");
  String fullPath = dir;
  if (!fullPath.endsWith("/")) fullPath += "/";
  fullPath += file;

  if (SD.remove(fullPath)) {
    // 删除成功，重定向回目录
    server.sendHeader("Location", "/?dir=" + dir);
    server.send(303);
  } else {
    server.send(500, "text/plain", "Delete failed");
  }
}

// 404 处理
void handleNotFound() {
  server.send(404, "text/plain", "404: Not Found");
}

void handleCreateFolder() {
  if (!server.authenticate(http_username, http_password)) {
    return server.requestAuthentication();
  }
  if (!server.hasArg("dir") || !server.hasArg("folderName")) {
    server.send(400, "text/plain", "Missing parameters: dir and folderName");
    return;
  }
  String dir = server.arg("dir");
  String folderName = server.arg("folderName");

  // 安全检查：禁止路径遍历
  if (folderName.indexOf("..") >= 0 || folderName.indexOf("/") >= 0 || folderName.indexOf("\\") >= 0) {
    server.send(400, "text/plain", "Invalid folder name");
    return;
  }

  String fullPath = dir;
  if (!fullPath.endsWith("/")) fullPath += "/";
  fullPath += folderName;

  if (SD.exists(fullPath)) {
    server.send(400, "text/plain", "Folder already exists");
    return;
  }

  if (SD.mkdir(fullPath)) {
    server.sendHeader("Location", "/?dir=" + dir);
    server.send(303);
  } else {
    server.send(500, "text/plain", "Failed to create folder");
  }
}

// 递归删除文件夹及其所有内容
bool deleteFolderRecursive(String path) {
  File dir = SD.open(path);
  if (!dir || !dir.isDirectory()) {
    return false;
  }

  File file = dir.openNextFile();
  while (file) {
    String filePath = path + "/" + String(file.name());
    if (file.isDirectory()) {
      // 递归删除子文件夹
      if (!deleteFolderRecursive(filePath)) {
        file.close();
        dir.close();
        return false;
      }
    } else {
      // 删除文件
      if (!SD.remove(filePath)) {
        file.close();
        dir.close();
        return false;
      }
    }
    file = dir.openNextFile();
  }
  dir.close();
  // 最后删除空文件夹本身
  return SD.rmdir(path);
}

void handleDeleteFolder() {
  if (!server.authenticate(http_username, http_password)) {
    return server.requestAuthentication();
  }
  if (!server.hasArg("dir") || !server.hasArg("folderName")) {
    server.send(400, "text/plain", "Missing parameters");
    return;
  }
  String dir = server.arg("dir");
  String folderName = server.arg("folderName");

  // 安全检查
  if (folderName.indexOf("..") >= 0 || folderName.indexOf("/") >= 0) {
    server.send(400, "text/plain", "Invalid folder name");
    return;
  }

  String fullPath = dir;
  if (!fullPath.endsWith("/")) fullPath += "/";
  fullPath += folderName;

  if (!SD.exists(fullPath) || !SD.open(fullPath).isDirectory()) {
    server.send(404, "text/plain", "Folder not found");
    return;
  }

  if (deleteFolderRecursive(fullPath)) {
    server.sendHeader("Location", "/?dir=" + dir);
    server.send(303);
  } else {
    server.send(500, "text/plain", "Failed to delete folder");
  }
}

//提升一下显示效果，写一些显示函数
//显示滑块
void HuaKuai(int ShuZhi, int ZuiDaZhi, int ZuiXiaoZhi, int x, int y, int ChangDu = 200, int GaoDu = 20, uint16_t bgColor = COLOR_GRAY) {
  if (ZuiDaZhi == ZuiXiaoZhi) {
    Serial.println("错误：进度条的最大值与最小值相等");
    LanPingGai();
  }
  if (ChangDu == 0) {
    Serial.println("错误：进度条的长度为0");
    LanPingGai();
  }
  if (GaoDu == 0) {
    Serial.println("错误：进度条的高度为0");
    LanPingGai();
  }
  if (bgColor == mainColor) {
    Serial.println("错误：背景色和主题色一致");
    LanPingGai();
  }
  if (x < 0 || y < 0 || x + ChangDu > 240 || y + GaoDu > 240) {
    Serial.println("错误：超出屏幕范围");
    LanPingGai();
  }
  if (ShuZhi > ZuiDaZhi || ShuZhi < ZuiXiaoZhi || ZuiDaZhi < ZuiXiaoZhi) {
    Serial.println("错误：数值错误");
    LanPingGai();
  }
  tft.fillRoundRect(x, y, ChangDu, GaoDu, 2, bgColor);
  int JinDuTiao_ChangDu = (ShuZhi - ZuiXiaoZhi) * (ChangDu - 4) / (ZuiDaZhi - ZuiXiaoZhi);
  tft.fillRoundRect(x + 2, y + 2, JinDuTiao_ChangDu, GaoDu - 4, 2, mainColor);
  tft.fillCircle(x + JinDuTiao_ChangDu, y + GaoDu / 2, GaoDu / 2, mainColor);
}

void XianShiKeChengBiao() {
  tft.startWrite();
  clearScreen(COLOR_BLACK);
  setHanziFont(FONT_15x16);
  setAsciiFont(FONT_ASCII_8x16);
  const char* Zhou[5] = {"周一", "周二", "周三", "周四", "周五"};
  for (int i = 0; i < 5; i++) {
    displayText(40 + i * 40, 0, Zhou[i], mainColor, COLOR_BLACK);
  }
  const char* DiJiJieKe[9] = {"一", "二", "三", "四", "", "五", "六", "七", "八"};
  for (int i = 0; i < 9; i++) {
    displayText(0, 20 + i * 20, DiJiJieKe[i], mainColor, COLOR_BLACK);
  }
  for (int i = 0; i < 9; i++) {
    if (i == 4) {
      displayText(160, 100, "午休", mainColor, COLOR_BLACK);
      continue;
    }
    for (int j = 0; j < 5; j++) {
      displayText(40 + 40 * j, 20 + 20 * i, KeChengBiao[i >= 4 ? i - 1 : i][j].c_str(), mainColor, COLOR_BLACK);
    }
  }
  if (ShiFouKeYiGaiDong) displayText(40 + 40 * KeCheng_x, 20 + 20 * KeCheng_y, KeChengBiao[KeCheng_y >= 4 ? KeCheng_y - 1 : KeCheng_y][KeCheng_x].c_str(), COLOR_BLACK, mainColor);
  tft.endWrite();
}

void saveKeChengBiao() {
  File file = SD.open("/kcb.txt", FILE_WRITE);
  if (!file) {
    Serial.println("保存失败：无法创建文件 /kcb.txt");
    return;
  }

  for (int i = 0; i < 8; i++) {
    for (int j = 0; j < 5; j++) {
      file.println(KeChengBiao[i][j]);  // 每个课程名单独一行
    }
  }
  file.close();
  Serial.println("课程表已保存到 /kcb.txt");
}

void loadKeChengBiao() {
  File file = SD.open("/kcb.txt", FILE_READ);
  if (!file) {
    Serial.println("读取失败：文件 /kcb.txt 不存在");
    return;
  }

  int index = 0;
  while (file.available() && index < 40) {
    String line = file.readStringUntil('\n');
    line.trim();  // 去除末尾的换行符和空白
    if (line.length() > 0) {
      int row = index / 5;
      int col = index % 5;
      KeChengBiao[row][col] = line;
      index++;
    }
  }
  file.close();

  if (index < 40) {
    Serial.println("警告：读取的行数不足 40，部分数据可能未更新");
  } else {
    Serial.println("课程表已从 /kcb.txt 加载");
  }
}

// 将小时:分钟转换为从午夜开始的分钟数（0 ~ 1439）
int timeToMinutes(int hour, int min) {
  return hour * 60 + min;
}

int timeToSeconds(int hour, int min) {
  return hour * 3600 + min * 60;
}

int getCurrentSeconds() {
  struct tm timeinfo;
  getLocalTime(&timeinfo);
  int hours, minutes, seconds;

  hours = timeinfo.tm_hour;
  minutes = timeinfo.tm_min;
  seconds = timeinfo.tm_sec;

  return hours * 3600 + minutes * 60 + seconds;
}

// 返回距离下一次事件（上课或下课）的秒数
int JuLiShangXiaKeShiJian() {
  int currentSec = getCurrentSeconds();

  // 将课程表起止时间转换为秒数
  int startSecs[numClasses];
  int endSecs[numClasses];
  for (int i = 0; i < numClasses; i++) {
    startSecs[i] = timeToSeconds(schedule[i].startHour, schedule[i].startMin);
    endSecs[i]   = timeToSeconds(schedule[i].endHour,   schedule[i].endMin);
  }

  // 检查是否在上课中
  for (int i = 0; i < numClasses; i++) {
    if (currentSec >= startSecs[i] && currentSec < endSecs[i]) {
      return endSecs[i] - currentSec;   // 距离下课秒数
    }
  }

  // 查找今天下一节课的开始时间
  int nextStart = -1;
  for (int i = 0; i < numClasses; i++) {
    if (currentSec < startSecs[i]) {
      nextStart = startSecs[i];
      break;
    }
  }

  if (nextStart != -1) {
    return nextStart - currentSec;        // 距离上课秒数
  } else {
    // 今天课程已结束，计算到明天第一节课的秒数
    int firstStart = startSecs[0];
    int secondsToMidnight = 24 * 3600 - currentSec;
    return secondsToMidnight + firstStart;
  }
}

// 判断当前是否在上课
bool ShiFouShangKe() {
  int currentSec = getCurrentSeconds();
  for (int i = 0; i < numClasses; i++) {
    int start = timeToSeconds(schedule[i].startHour, schedule[i].startMin);
    int end   = timeToSeconds(schedule[i].endHour,   schedule[i].endMin);
    if (currentSec >= start && currentSec < end) {
      return true;
    }
  }
  return false;
}

void drawChineseFast(int x, int y, const uint8_t *data, int w, int h, uint16_t color) {
  int bytesPerRow = (w + 7) / 8;
  for (int row = 0; row < h; row++) {
    for (int colByte = 0; colByte < bytesPerRow; colByte++) {
      uint8_t byte = data[row * bytesPerRow + colByte];
      if (byte == 0) continue; // 跳过全0字节加速
      for (int bit = 0; bit < 8; bit++) {
        if (byte & (0x80 >> bit)) {
          int xPos = x + colByte * 8 + bit;
          tft.drawPixel(xPos, y + row, color);
        }
      }
    }
  }
}

// 从文件中读取下一帧 JPEG 数据，返回帧大小（字节）。如果传入 buffer 为 NULL，则只移动文件指针。
int readNextJpegFrame(File &file, uint8_t *buffer, int bufSize, int estimatedSize = 0) {
  const int SOI_MARKER = 0xD8;
  const int EOI_MARKER = 0xD9;

  int index = 0;
  bool foundSOI = false;
  uint32_t posAfterSOI = 0; // 记录 SOI 之后的位置（即帧数据开始处）

  // --- 查找 SOI ---
  while (file.available()) {
    int c = file.read();
    if (c < 0) return -1;
    if (c == 0xFF) {
      int next = file.read();
      if (next < 0) return -2;
      if (next == SOI_MARKER) {
        foundSOI = true;
        posAfterSOI = file.position(); // 此时文件指针在 SOI 之后
        if (buffer && index + 2 <= bufSize) {
          buffer[index++] = 0xFF;
          buffer[index++] = SOI_MARKER;
        } else if (buffer) {
          return -3; // 缓冲区不足
        }
        break;
      }
    }
  }
  if (!foundSOI) return -4;

  // --- 批量读取估计大小的数据（如果提供了估计值）---
  if (estimatedSize > 0 && buffer) {
    int toRead = estimatedSize;
    if (toRead > bufSize - index) toRead = bufSize - index;
    int bytesRead = file.read(buffer + index, toRead);
    if (bytesRead > 0) {
      // 在刚读取的数据中查找 EOI
      for (int i = 0; i < bytesRead - 1; i++) {
        if (buffer[index + i] == 0xFF && buffer[index + i + 1] == EOI_MARKER) {
          int frameSize = index + i + 2;
          // 关键修正：将文件指针定位到 EOI 之后
          file.seek(posAfterSOI + frameSize);
          return frameSize;
        }
      }
      // 没找到，更新 index，继续逐字节
      index += bytesRead;
    }
  }

  // --- 逐字节读取剩余数据，直到找到 EOI ---
  while (file.available()) {
    int c = file.read();
    if (c < 0) return -5;
    if (buffer) {
      if (index >= bufSize) return -6;
      buffer[index++] = c;
    } else {
      index++;
    }
    if (c == 0xFF) {
      int next = file.read();
      if (next < 0) return -7;
      if (buffer) {
        if (index >= bufSize) return -6;
        buffer[index++] = next;
      } else {
        index++;
      }
      if (next == EOI_MARKER) {
        // 逐字节模式下，文件指针已经在 EOI 之后，直接返回
        return index;
      }
    }
  }
  return -8; // 文件结束而未找到 EOI
}

void handleVideoPlayback() {
  if (!videoPlaying || videoPaused) return;
  if (!videoFile) {
    Serial.println("视频文件无效，停止播放");
    videoPlaying = false;
    return;
  }
  int64_t nowTime = millis();
  if (nowTime < videoNextFrameTime) return;

  int estimated = (lastFrameSize > 0) ? lastFrameSize * 2 : 0;
  int frameSize = readNextJpegFrame(videoFile, frameBuffer, 20 * 1024, estimated);
  if (frameSize <= 0) {
    Serial.printf("读取帧失败，错误码: %d\n", frameSize);
    stopPlayback();
    mode = 1; // 返回主菜单
    ZhuJieMian();
    return;
  }

  // 更新上一帧大小
  lastFrameSize = frameSize;

  // 解码显示
  JRESULT res = TJpgDec.drawJpg(0, 0, frameBuffer, frameSize);
  if (res != JDR_OK) {
    Serial.printf("解码失败，错误码: %d\n", res);
  } else {
    videoCurrentFrame++;
    videoNextFrameTime = nowTime + VIDEO_FRAME_INTERVAL;
  }

  // 帧率统计（可选）
  frameCount++;
  unsigned long now = millis();
  if (now - lastFpsTime >= 1000) {
    actualFps = frameCount / ((now - lastFpsTime) / 1000.0);
    Serial.printf("实际帧率: %.2f fps\n", actualFps);
    frameCount = 0;
    lastFpsTime = now;
  }
}

void startPlayback(const char* videoPath, const char* audioPath) {
  if (videoPlaying) {
    stopPlayback();
  }

  videoFile = SD.open(videoPath, FILE_READ);
  if (!videoFile) {
    Serial.println("无法打开视频文件");
    videoPlaying = false;
    return;
  }

  // 分配帧缓冲区
  if (!frameBuffer) {
    frameBuffer = (uint8_t*)malloc(20 * 1024);
    if (!frameBuffer) {
      Serial.println("无法分配帧缓冲区");
      videoFile.close();
      return;
    }
  }

  Serial.printf("视频文件大小: %d 字节\n", videoFile.size());

  // 启动音频播放
  if (!audio.connecttoFS(SD, audioPath)) {
    Serial.println("音频播放启动失败");//继续播放
  } else {
    audioShouldPlay.store(true);   // 让音频任务开始工作
  }

  videoPlaying = true;
  videoCurrentFrame = 0;
  videoNextFrameTime = millis() + VIDEO_FRAME_INTERVAL;
  Serial.println("开始播放...");
}

void stopPlayback() {
  if (videoPlaying) {
    videoFile.close();
    videoPlaying = false;
    audio.stopSong();
  }

  // 请求音频任务停止
  audioStopRequested.store(true);

  if (frameBuffer) {
    free(frameBuffer);
    frameBuffer = nullptr;
  }
}

void audioTask(void *pvParameters) {
  while (1) {
    if (audioShouldPlay.load()) {
      audio.loop();
      if (audioStopRequested.load()) {
        audio.stopSong();
        audioShouldPlay.store(false);
        audioStopRequested.store(false);
      }
      delay(1); // 让出CPU，但保持高频
    } else {
      delay(10);
    }
  }
}

//=============================双ESP32协调运行长代码功能================================
uint16_t crc16(const uint8_t* data, size_t len) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (int j = 0; j < 8; j++) {
      if (crc & 1) crc = (crc >> 1) ^ 0xA001;
      else crc >>= 1;
    }
  }
  return crc;
}
bool inRemoteScript = false;  // 在进入远程脚本模式时设为 true
WiFiClient slave;

bool connectToSlave() {
  WiFi.disconnect(true);
  WiFi.begin("ESP32_Slave", "12345678");
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    attempts++;
  }
  if (WiFi.status() != WL_CONNECTED) return false;
  Serial.println("连接成功，尝试连接从机服务器");
  if (!slave.connect(IPAddress(192, 168, 4, 1), 9999)) return false;
  Serial.println("连接服务器成功，准备握手");
  JsonDocument doc;
  // 发送握手
  doc["type"] = "handshake";
  doc["data"]["msg"] = "hello";
  String msg;
  serializeJson(doc, msg);
  slave.println(msg);

  // 等待响应
  String resp = slave.readStringUntil('\n');
  JsonDocument respDoc;
  deserializeJson(respDoc, resp);
  if (respDoc["type"] == "handshake_resp" && respDoc["data"]["status"] == "ok") {
    Serial.println("握手成功");
    return true;
  }
  Serial.println("握手失败");
  return false;
}

bool sendFileToSlave(String filePath) {
  Serial.println("sendFileToSlave 开始");
  File f = SD.open(filePath, FILE_READ);
  if (!f) return false;
  String filename = filePath.substring(filePath.lastIndexOf('/') + 1);
  size_t fileSize = f.size();
  Serial.print("文件大小：");
  Serial.println(fileSize);
  int chunks = (fileSize + CHUNK_SIZE - 1) / CHUNK_SIZE;
  JsonDocument doc;

  // 1. 发送 file_start
  {
    doc["type"] = "file_start";
    doc["name"] = filename;
    doc["size"] = fileSize;
    doc["chunks"] = chunks;
    String msg;
    serializeJson(doc, msg);
    slave.println(msg);
    if (!waitForAck()) {
      f.close();
      return false;
    }
    Serial.println("已发送file_start指令");
    setHanziFont(FONT_15x16);
    setAsciiFont(FONT_ASCII_8x16);
    displayText(10, 10, ("发送: " + filename).c_str(), COLOR_WHITE, COLOR_BLACK);
    displayText(10, 30, ("大小: " + String(fileSize) + " 字节").c_str(), COLOR_WHITE, COLOR_BLACK);
    displayText(10, 50, ("块数: " + String(chunks)).c_str(), COLOR_WHITE, COLOR_BLACK);
  }

  // 绘制进度条背景 (使用 HuaKuai 函数需要坐标和尺寸)
  int progressX = 20, progressY = 100, progressWidth = 200, progressHeight = 20;
  // 先画一个背景框（HuaKuai 内部会填充背景色，但我们可以简单填充灰色矩形）
  tft.fillRect(progressX, progressY, progressWidth, progressHeight, COLOR_DARKGRAY);
  tft.drawRect(progressX, progressY, progressWidth, progressHeight, COLOR_WHITE);

  // 2. 分块发送并同时计算 CRC
  uint8_t buffer[CHUNK_SIZE];
  uint16_t crc = 0xFFFF;
  f.seek(0);
  for (int i = 0; i < chunks; i++) {
    int len = f.read(buffer, CHUNK_SIZE);
    // 更新 CRC
    for (int j = 0; j < len; j++) {
      crc ^= buffer[j];
      for (int k = 0; k < 8; k++) {
        if (crc & 1) crc = (crc >> 1) ^ 0xA001;
        else crc >>= 1;
      }
    }
    String chunkB64 = base64::encode(buffer, len);
    doc["type"] = "file_data";
    doc["index"] = i;
    doc["chunk"] = chunkB64;
    String msg;
    serializeJson(doc, msg);
    slave.println(msg);
    if (!waitForAck()) {
      f.close();
      return false;
    }
    Serial.println("已发送" + String(i) + "块数据");
    Serial.println("总计" + String(chunks) + "块数据");
    int current = i + 1;
    int fillWidth = current * progressWidth / chunks;
    tft.fillRect(progressX, progressY, fillWidth, progressHeight, COLOR_GREEN);

    // 显示百分比文字
    int percent = current * 100 / chunks;
    char percentStr[8];
    sprintf(percentStr, "%d%%", percent);
    tft.fillRect(progressX + progressWidth + 5, progressY, 40, progressHeight, COLOR_BLACK);
    displayText(progressX + progressWidth + 5, progressY + 2, percentStr, COLOR_WHITE, COLOR_BLACK);
  }
  f.close();

  // 3. 发送 file_end
  {
    doc["type"] = "file_end";
    doc["crc"] = crc;
    String msg;
    serializeJson(doc, msg);
    slave.println(msg);
    if (!waitForAck()) return false;
  }
  return true;
}

bool waitForAck() {
  unsigned long timeout = millis() + 5000;
  JsonDocument doc;
  while (!slave.available() && millis() < timeout) delay(10);
  if (!slave.available()) return false;
  String resp = slave.readStringUntil('\n');
  DeserializationError error = deserializeJson(doc, resp);
  if (error) {
    Serial.print("JSON parse error in waitForAck: ");
    Serial.println(error.c_str());
    return false;
  }
  return (doc["type"] == "file_resp" && doc["status"] == "ok");
}

// 处理单个 action，返回结果字符串
String handleAction(const String& action, JsonArray params) {
  // 清屏
  if (action == "clearScreen") {
    uint16_t color = (uint16_t)strtol(params[0], NULL, 16);
    clearScreen(color);
    return "ok";
  }
  // 填充矩形
  else if (action == "fillRect") {
    int x = params[0], y = params[1], w = params[2], h = params[3];
    uint32_t color = strtoul(params[4], NULL, 16);
    tft.fillRect(x, y, w, h, color);
    return "ok";
  }
  // 获取按钮状态
  else if (action == "get_button") {
    String btn = "";
    const char* btnNames[] = {"UP", "DOWN", "LEFT", "RIGHT", "OK", "CANCEL"};
    for (int i = 0; i < 6; i++) {
      if (buttonPressed[i]) {
        btn = btnNames[i];
        buttonPressed[i] = false;
        break;
      }
    }
    if (btn == "") { // 检查长按
      const char* longNames[] = {"UP_LONG", "DOWN_LONG", "LEFT_LONG", "RIGHT_LONG", "OK_LONG", "CANCEL_LONG"};
      for (int i = 0; i < 6; i++) {
        if (buttonPressedLong[i]) {
          btn = longNames[i];
          buttonPressedLong[i] = false;
          break;
        }
      }
    }
    return btn;
  }
  // 读取文件
  else if (action == "readFile") {
    String path = params[0].as<String>();
    File f = SD.open(path, FILE_READ);
    if (!f) return "error";
    String content = f.readString();
    f.close();
    return content;
  }
  // 打印到串口
  else if (action == "print") {
    Serial.println(params[0].as<String>());
    return "ok";
  }
  // 显示文本
  else if (action == "displayText") {
    int x = params[0], y = params[1];
    String text = params[2];
    uint16_t color = (uint16_t)strtol(params[3].as<String>().c_str(), NULL, 16);
    uint16_t bg = (uint16_t)strtol(params[4].as<String>().c_str(), NULL, 16);
    displayText(x, y, text.c_str(), color, bg);
    return "ok";
  }
  // 设置中文字体
  else if (action == "setHanziFont") {
    String font = params[0];
    if (font == "FONT_15x16") setHanziFont(FONT_15x16);
    else if (font == "FONT_11x12") setHanziFont(FONT_11x12);
    else if (font == "FONT_24x24") setHanziFont(FONT_24x24);
    else if (font == "FONT_32x32") setHanziFont(FONT_32x32);
    else return "error";
    return "ok";
  }
  // 设置 ASCII 字体
  else if (action == "setAsciiFont") {
    String font = params[0];
    if (font == "FONT_ASCII_5x7") setAsciiFont(FONT_ASCII_5x7);
    else if (font == "FONT_ASCII_8x16") setAsciiFont(FONT_ASCII_8x16);
    else if (font == "FONT_ASCII_12x24") setAsciiFont(FONT_ASCII_12x24);
    else if (font == "FONT_ASCII_16x32") setAsciiFont(FONT_ASCII_16x32);
    else return "error";
    return "ok";
  }
  // 画点
  else if (action == "drawPixel") {
    int x = params[0].as<int>(), y = params[1].as<int>();
    uint16_t color = (uint16_t)strtol(params[2].as<String>().c_str(), NULL, 16);
    tft.drawPixel(x, y, color);
    return "ok";
  }
  // 画线
  else if (action == "drawLine") {
    int x0 = params[0].as<int>(), y0 = params[1].as<int>();
    int x1 = params[2].as<int>(), y1 = params[3].as<int>();
    uint16_t color = (uint16_t)strtol(params[4].as<String>().c_str(), NULL, 16);
    tft.drawLine(x0, y0, x1, y1, color);
    return "ok";
  }
  // 画圆
  else if (action == "drawCircle") {
    int x = params[0].as<int>(), y = params[1].as<int>(), r = params[2].as<int>();
    uint16_t color = (uint16_t)strtol(params[3].as<String>().c_str(), NULL, 16);
    tft.drawCircle(x, y, r, color);
    return "ok";
  }
  // 填充圆
  else if (action == "fillCircle") {
    int x = params[0].as<int>(), y = params[1].as<int>(), r = params[2].as<int>();
    uint16_t color = (uint16_t)strtol(params[3].as<String>().c_str(), NULL, 16);
    tft.fillCircle(x, y, r, color);
    return "ok";
  }
  // 画矩形框
  else if (action == "drawRect") {
    int x = params[0].as<int>(), y = params[1].as<int>(), w = params[2].as<int>(), h = params[3].as<int>();
    uint16_t color = (uint16_t)strtol(params[4].as<String>().c_str(), NULL, 16);
    tft.drawRect(x, y, w, h, color);
    return "ok";
  }
  // 画圆角矩形框
  else if (action == "drawRoundRect") {
    int x = params[0].as<int>(), y = params[1].as<int>(), w = params[2].as<int>(), h = params[3].as<int>(), r = params[4].as<int>();
    uint16_t color = (uint16_t)strtol(params[5].as<String>().c_str(), NULL, 16);
    tft.drawRoundRect(x, y, w, h, r, color);
    return "ok";
  }
  // 填充圆角矩形
  else if (action == "fillRoundRect") {
    int x = params[0].as<int>(), y = params[1].as<int>(), w = params[2].as<int>(), h = params[3].as<int>(), r = params[4].as<int>();
    uint16_t color = (uint16_t)strtol(params[5].as<String>().c_str(), NULL, 16);
    tft.fillRoundRect(x, y, w, h, r, color);
    return "ok";
  }
  // 设置文字大小
  else if (action == "setTextSize") {
    int size = params[0].as<int>();
    tft.setTextSize(size);
    return "ok";
  }
  // 设置自动换行
  else if (action == "setTextWrap") {
    bool wrap = params[0].as<bool>();
    tft.setTextWrap(wrap);
    return "ok";
  }
  // 获取文本宽度
  else if (action == "getTextWidth") {
    String text = params[0].as<String>();
    int w = tft.textWidth(text);
    return String(w);
  }
  // 显示 JPG 图片
  else if (action == "drawJpg") {
    String path = params[0].as<String>();
    int x = params[1].as<int>(), y = params[2].as<int>();
    File jpgFile = SD.open(path, FILE_READ);
    if (!jpgFile) return "error: file not found";
    TJpgDec.drawFsJpg(x, y, jpgFile);
    jpgFile.close();
    return "ok";
  }
  // 列出目录
  else if (action == "listDir") {
    String path = params[0].as<String>();
    File dir = SD.open(path);
    if (!dir || !dir.isDirectory()) return "error";
    String list = "[";
    File entry = dir.openNextFile();
    while (entry) {
      if (list.length() > 1) list += ",";
      list += "\"" + String(entry.name()) + "\"";
      entry.close();
      entry = dir.openNextFile();
    }
    list += "]";
    dir.close();
    return list;
  }
  // 创建目录
  else if (action == "mkdir") {
    String path = params[0].as<String>();
    return SD.mkdir(path) ? "ok" : "error";
  }
  // 删除文件
  else if (action == "removeFile") {
    String path = params[0].as<String>();
    return SD.remove(path) ? "ok" : "error";
  }
  // 重命名
  else if (action == "renameFile") {
    String oldPath = params[0].as<String>();
    String newPath = params[1].as<String>();
    return SD.rename(oldPath, newPath) ? "ok" : "error";
  }
  // 检查文件是否存在
  else if (action == "fileExists") {
    String path = params[0].as<String>();
    return SD.exists(path) ? "true" : "false";
  }
  // 写文件
  else if (action == "writeFile") {
    String path = params[0].as<String>();
    String content = params[1].as<String>();
    File f = SD.open(path, FILE_WRITE);
    if (!f) return "error";
    f.print(content);
    f.close();
    return "ok";
  }
  // 获取剩余内存
  else if (action == "getFreeHeap") {
    return String(ESP.getFreeHeap());
  }
  // 获取 CPU 频率
  else if (action == "getCpuFreq") {
    return String(ESP.getCpuFreqMHz());
  }
  // 重启主机
  else if (action == "restart") {
    delay(100);
    ESP.restart();
    return "ok";
  }
  else {
    return "unknown";
  }
}

// 运行从机脚本
void runScriptOnSlave(String path) {
  Serial.println("进入 runScriptOnSlave");
  Serial.print("尝试打开文件: ");
  Serial.println(path);
  File f = SD.open(path, FILE_READ);
  if (!f) {
    Serial.println("文件打开失败");
    return;
  }
  Serial.println("文件打开成功");
  f.close();

  Serial.println("调用 sendFileToSlave...");
  if (!sendFileToSlave(path)) {
    Serial.println("文件发送失败");
    return;
  }
  Serial.println("文件发送成功");

  // 发送 run 命令
  {
    JsonDocument runDoc;
    runDoc["type"] = "run";
    String msg;
    serializeJson(runDoc, msg);
    slave.println(msg);
  }

  // 等待 run_resp
  String resp = slave.readStringUntil('\n');
  JsonDocument respDoc;
  deserializeJson(respDoc, resp);
  if (respDoc["type"] != "run_resp" || respDoc["status"] != "running") {
    Serial.println("运行失败");
    return;
  }

  // 主循环
  while (slave.connected()) {
    button(); // 更新按钮状态

    if (slave.available()) {
      String line = slave.readStringUntil('\n');
      JsonDocument doc;
      DeserializationError error = deserializeJson(doc, line);
      if (error) {
        Serial.print("JSON解析错误: ");
        Serial.println(error.c_str());
        continue;
      }

      String type = doc["type"];
      if (type == "periph_req") {
        String action = doc["action"];
        JsonArray params = doc["params"];
        String result;

        if (action == "batch") {
          // 批量处理
          JsonArray cmds = params;
          String resultArr = "[";
          int idx = 0;
          for (JsonVariant cmdVar : cmds) {
            JsonObject cmd = cmdVar.as<JsonObject>();
            String subAction = cmd["action"];
            JsonArray subParams = cmd["params"];
            String subResult = handleAction(subAction, subParams);
            if (idx > 0) resultArr += ",";
            resultArr += "\"" + subResult + "\"";
            idx++;
          }
          resultArr += "]";
          result = resultArr;
        } else {
          result = handleAction(action, params);
        }

        // 回复
        JsonDocument respDoc;
        respDoc["type"] = "periph_resp";
        respDoc["status"] = "ok";
        respDoc["result"] = result;
        String respMsg;
        serializeJson(respDoc, respMsg);
        slave.println(respMsg);
      }
      else if (type == "done") {
        Serial.println("脚本执行完毕");
        break;
      }
      else if (type == "error") {
        Serial.print("从机错误: ");
        Serial.println(doc["msg"].as<String>());
        break;
      }
    }

    delay(10);
  }

  slave.stop();
}

void checkAndSendButtonEvents() {
  button();
  const char* btnNames[] = {"UP", "DOWN", "LEFT", "RIGHT", "OK", "CANCEL"};
  JsonDocument doc;
  for (int i = 0; i < 6; i++) {
    if (buttonPressed[i]) {
      doc["type"] = "event";
      doc["button"] = btnNames[i];
      String msg;
      serializeJson(doc, msg);
      slave.println(msg);
      buttonPressed[i] = false;
    }
    if (buttonPressedLong[i]) {
      doc["type"] = "event_long";
      doc["button"] = btnNames[i];
      String msg;
      serializeJson(doc, msg);
      slave.println(msg);
      buttonPressedLong[i] = false;  // 修正这里
    }
  }
}

bool isPythonFile(String filename) {
  return filename.endsWith(".py") || filename.endsWith(".PY");
}

void scanPythonFiles(File dir, String basePath) {
  if (!basePath.endsWith("/")) basePath += "/";
  while (File entry = dir.openNextFile()) {
    if (PythonEntryCount >= MAX_Python_ENTRIES) break;
    String name = entry.name();
    // 跳过隐藏文件和系统文件
    if (name.startsWith(".") || name == "System Volume Information") {
      entry.close();
      continue;
    }
    String fullPath = basePath + name;
    fullPath.replace("//", "/");
    if (entry.isDirectory()) {
      PythonEntries[PythonEntryCount] = {name, fullPath, true};
      PythonEntryCount++;
    } else if (isPythonFile(name)) {
      PythonEntries[PythonEntryCount] = {name, fullPath, false};
      PythonEntryCount++;
    }
    entry.close();
  }
}

void browsePythonPath(String path) {
  PythonEntryCount = 0;
  currentPythonPath = path;
  selectedPython = 0;
  File dir = SD.open(path);
  if (!dir || !dir.isDirectory()) {
    if (dir) dir.close();
    return;
  }
  // 如果不是根目录，添加返回上级的条目
  if (path != "/") {
    PythonEntries[PythonEntryCount] = {"..", getParentPath(path), true};
    PythonEntryCount++;
  }
  scanPythonFiles(dir, path);
  dir.close();
}

void showPythonList() {
  tft.startWrite();
  clearScreen(COLOR_BLACK);
  setHanziFont(FONT_24x24);
  setAsciiFont(FONT_ASCII_12x24);

  // 标题
  String title = "选择脚本: " + currentPythonPath;
  if (title.length() > 22) title = title.substring(0, 22);
  displayTextCenter(120, 5, title.c_str(), mainColor, COLOR_BLACK);

  setHanziFont(FONT_15x16);
  setAsciiFont(FONT_ASCII_8x16);

  // 列表显示（最多5行，可滚动）
  int visibleLines = 5;
  int startIndex = 0;
  if (PythonEntryCount > visibleLines) {
    startIndex = min(max(0, selectedPython - 2), PythonEntryCount - visibleLines);
  }
  for (int i = 0; i < visibleLines && (startIndex + i) < PythonEntryCount; i++) {
    int idx = startIndex + i;
    int y = 40 + i * 30;
    // 高亮当前选中的行
    if (idx == selectedPython) {
      tft.fillRect(0, y - 2, 240, 28, mainColor);
    }
    // 显示图标和文件名
    String displayName = PythonEntries[idx].name;
    if (PythonEntries[idx].isDirectory) {
      displayText(10, y, "[D]", COLOR_WHITE, (idx == selectedPython) ? mainColor : COLOR_BLACK);
      displayName = "/" + displayName;
    } else {
      displayText(10, y, "[D]", COLOR_WHITE, (idx == selectedPython) ? mainColor : COLOR_BLACK);
    }
    if (displayName.length() > 22) displayName = displayName.substring(0, 22);
    displayText(35, y, displayName.c_str(), COLOR_WHITE, (idx == selectedPython) ? mainColor : COLOR_BLACK);
  }

  // 滚动指示器
  if (PythonEntryCount > visibleLines) {
    int scrollBarY = 40 + (selectedPython - startIndex) * 30;
    tft.fillRect(230, scrollBarY, 4, 28, mainColor);
  }

  tft.endWrite();
}

void handlePythonSelection() {
  if (PythonEntryCount == 0) return;
  PythonEntry &selected = PythonEntries[selectedPython];
  if (selected.isDirectory) {
    // 进入文件夹或返回上级
    browsePythonPath(selected.fullPath);
    showPythonList();
  } else {
    // 选中 .py 文件，准备运行
    clearScreen(COLOR_BLACK);
    displayTextCenter(120, 100, "正在连接从机...", COLOR_YELLOW, COLOR_BLACK);
    if (connectToSlave()) {
      // 上传并运行脚本（使用之前实现的 runScriptOnSlave 函数）
      runScriptOnSlave(selected.fullPath);
    } else {
      displayTextCenter(120, 130, "连接从机失败", COLOR_RED, COLOR_BLACK);
      delay(1500);
    }
    // 返回脚本列表（或主界面）
    browsePythonPath(currentScriptPath);
    showPythonList();
  }
}

void initWifi() {
  int wifiNumber = WiFi.scanNetworks();
  String wifiNames[20];
  int wifiRssi[20];
  bool wifiShiFouJiaMi[20];

  if (wifiNumber != 0) {
    for (int i = 0; i < min(wifiNumber, 20); i++) {
      wifiNames[i] = WiFi.SSID(i);
      wifiRssi[i] = WiFi.RSSI(i);
      wifiShiFouJiaMi[i] = (WiFi.encryptionType(i) != WIFI_AUTH_OPEN);
    }
  }

  // 按信号强度排序
  for (int i = 0; i < min(wifiNumber, 20) - 1; i++) {
    for (int j = i + 1; j < min(wifiNumber, 20); j++) {
      if (wifiRssi[j] > wifiRssi[i]) {
        // 交换
        String tempName = wifiNames[i];
        wifiNames[i] = wifiNames[j];
        wifiNames[j] = tempName;

        int tempRssi = wifiRssi[i];
        wifiRssi[i] = wifiRssi[j];
        wifiRssi[j] = tempRssi;

        bool tempEnc = wifiShiFouJiaMi[i];
        wifiShiFouJiaMi[i] = wifiShiFouJiaMi[j];
        wifiShiFouJiaMi[j] = tempEnc;
      }
    }
  }

  for (int i = 0; i < min(wifiNumber, 20) - 1; i++) {
    String path = "/" + String(wifiNames[i]);
    Serial.println(SPIFFS.exists(path.c_str()));
    if (SPIFFS.exists(path.c_str())) {
      String password = readFile(SPIFFS, path.c_str());
      Serial.println(password);
      Serial.println(wifiNames[i]);
      WiFi.begin(wifiNames[i].c_str(), password.c_str());
      int wifiRetry = 0;
      while (WiFi.status() != WL_CONNECTED && wifiRetry < 20) {
        delay(500);
        Serial.print(".");
        wifiRetry++;
      }
      if (WiFi.status() == WL_CONNECTED) break;
    }
  }
  if (WiFi.status() != WL_CONNECTED) {
    for (int i = 0; i < min(wifiNumber, 20) - 1; i++) {
      if (!wifiShiFouJiaMi[i]) {
        WiFi.begin(wifiNames[i].c_str(), "");
        int wifiRetry = 0;
        while (WiFi.status() != WL_CONNECTED && wifiRetry < 20) {
          delay(500);
          Serial.print(".");
          wifiRetry++;
        }
        if (WiFi.status() == WL_CONNECTED) break;
      }
    }
  }
  if (WiFi.status() != WL_CONNECTED) WiFi.disconnect(1);
}

// ===================初始化===============（基本完成，等待添加新功能，老屎山建议不要乱动）
void setup() {
  Serial.begin(115200);

  xTaskCreatePinnedToCore(
    audioTask,       // 任务函数
    "audioTask",     // 任务名称
    8192,            // 栈大小（字节），可适当调整
    NULL,            // 参数
    1,               // 优先级（高于默认的1）
    NULL,            // 任务句柄（不需要）
    0                // 核心0
  );

  initSDCard();
  // 初始化显示
  initScreen();
  initFontChip(15, 14, 13, 12);

  //初始化背光
  pinMode(BeiGuang, OUTPUT);
  analogWrite(BeiGuang, LiangDu);

  // 显示启动信息
  tft.fillScreen(COLOR_BLACK);
  displayTextCenter(120, 100, "系统启动中...", COLOR_WHITE, COLOR_BLACK);
  delay(1000);

  // 初始化SPIFFS
  if (!SPIFFS.begin(true)) {
    Serial.println("SPIFFS Mount Failed");
    tft.fillScreen(COLOR_BLACK);
    displayTextCenter(120, 120, "SPIFFS初始化失败", COLOR_RED, COLOR_BLACK);
    delay(2000);
  } else {
    Serial.println("SPIFFS初始化成功");
  }

  // 配置NTP时间
  configTime(timeZone * 3600, 0, ntpServer);

  initWifi();

  if (WiFi.status() == WL_CONNECT_FAILED) {
    Serial.println("wifi连接失败");
    tft.fillScreen(COLOR_BLACK);
    displayTextCenter(120, 140, "wifi连接失败", COLOR_RED, COLOR_BLACK);
    delay(1000);
    // 手动设置系统时间为一个合理的默认值（例如 2026-03-30 08:00:00）
    struct tm tm = {0};
    tm.tm_year = 2026 - 1900;
    tm.tm_mon = 3 - 1;
    tm.tm_mday = 30;
    tm.tm_hour = 8;
    tm.tm_min = 0;
    tm.tm_sec = 0;
    time_t t = mktime(&tm);
    struct timeval tv = { t, 0 };
    settimeofday(&tv, nullptr);
    WiFi.disconnect(true);
  } else if (WiFi.status() == WL_CONNECTED) {
    Serial.println("wifi连接成功");

    // 等待时间同步
    Serial.println("等待时间同步...");
    int timeRetry = 0;
    time_t now = time(nullptr);

    while (now < 1000 && timeRetry < 20) {
      delay(500);
      now = time(nullptr);
      Serial.print(".");
      timeRetry++;
    }

    if (now > 1000) {
      Serial.println("时间同步成功");
      struct tm timeinfo;
      getLocalTime(&timeinfo);
      nian = timeinfo.tm_year + 1900;
      yue = timeinfo.tm_mon + 1;
      ri = timeinfo.tm_mday;

      ShiFouLianJieWiFi = true;
    } else {
      Serial.println("时间同步失败");
    }
    // 设置路由
    server.on("/", handleRoot);
    server.on("/upload", HTTP_POST, []() {
      // 上传完成后的回调（此处可不做处理，因为上传过程由 handleUpload 接管）
      // 但为了完整性，可以什么都不做
    }, handleUpload);
    server.on("/download", handleDownload);
    server.on("/delete", HTTP_POST, handleDelete);
    server.onNotFound(handleNotFound);
    server.on("/mkdir", HTTP_POST, handleCreateFolder);
    server.on("/rmdir", HTTP_POST, handleDeleteFolder);

    server.begin();
    Serial.println("HTTP server started");
  } else {
    Serial.println("wifi连接失败");
    tft.fillScreen(COLOR_BLACK);
    displayTextCenter(120, 140, "wifi连接失败", COLOR_RED, COLOR_BLACK);
    delay(1000);
    // 手动设置系统时间为一个合理的默认值（例如 2026-03-30 08:00:00）
    struct tm tm = {0};
    tm.tm_year = 2026 - 1900;
    tm.tm_mon = 4 - 1;
    tm.tm_mday = 18;
    tm.tm_hour = 8;
    tm.tm_min = 0;
    tm.tm_sec = 0;
    time_t t = mktime(&tm);
    struct timeval tv = { t, 0 };
    settimeofday(&tv, nullptr);
    WiFi.disconnect(true);
  }

  for (int i = 0; i < settingCount; i++) {
    settingItems[i].iconWidth = getIconWidth(settingItems[i].icon);
    settingItems[i].iconHeight = getIconHeight(settingItems[i].icon);
  }

  // 初始化按钮引脚
  pinMode(UP, INPUT_PULLUP);
  pinMode(DOWN, INPUT_PULLUP);
  pinMode(RIGHT, INPUT);
  pinMode(LEFT, INPUT);
  pinMode(OK, INPUT);
  pinMode(CANCEL, INPUT_PULLUP);
  analogReadResolution(12);  // 设置ADC分辨率12位

  loadSettings();
  loadKeChengBiao();

  tft.initDMA();
  setupAudio();
  TJpgDec.setCallback(tft_output);
  tft.setSwapBytes(true);   // 交换字节序，适配大多数屏幕

  Serial.println("系统初始化完成");
  randomSeed(analogRead(0));

  fm.begin();                 // 初始化文件管理器（使用默认240x240）
  fm.onFileOpen = openFile;   // 设置打开文件的回调函数

  // 清屏，准备显示时钟
  tft.fillScreen(COLOR_BLACK);

  if (WiFi.status() == WL_CONNECTED) {
    // 强制第一次显示
    lastHours = -1;
    lastMinutes = -1;
    ShiZhong();
  } else {
    mode = 1;
    ZhuJieMian();
  }
}
// ===============主循环=====================（基本完成，等待添加新功能，delay（1）不要乱动，不然崩（别问我怎么知道的））
void loop() {
  if (mode == 0) {
    if (millis() - ShangYiCiXianShiShiJian >= 1000 && !ShiFouXiPing) {
      ShangYiCiXianShiShiJian = millis();
      ShiZhong();
    }
  }
  if ((JuLiShangXiaKeShiJian() >= 600 && JuLiShangXiaKeShiJian() <= 610 && ShiFouShangKe) || (JuLiShangXiaKeShiJian() >= 300 && JuLiShangXiaKeShiJian() <= 310 && ShiFouShangKe) || (JuLiShangXiaKeShiJian() >= 0 && JuLiShangXiaKeShiJian() <= 60 && ShiFouShangKe) || (JuLiShangXiaKeShiJian() >= 120 && JuLiShangXiaKeShiJian() <= 130 && !ShiFouShangKe) || (JuLiShangXiaKeShiJian() >= 0 && JuLiShangXiaKeShiJian() <= 60 && !ShiFouShangKe)) {
    ShangYiCiAnNiuShiJian = millis();
  }
  debugWithSerial();
  button();
  if ((millis() - ShangYiCiBaoCunShiJian) > 3600000) {
    saveSettings();
    ShangYiCiBaoCunShiJian = millis();
  }
  if ((millis() - ShangYiCiAnNiuShiJian > LiangPingShiJian) && ShiFouXiPing == false) {
    analogWrite(BeiGuang, 0);
    ShiFouXiPing = true;
  }
  if ((millis() - ShangYiCiAnNiuShiJian < LiangPingShiJian) && ShiFouXiPing == true) {
    analogWrite(BeiGuang, LiangDu);
    ShiFouXiPing = false;
  }

  if (ShiFouKaiQiJiaoYan && !ShiFouZhengChang()) {
    mode = 0;
    delay(1);
    Serial.println(ShiFouZhengChang() ? "true" : "false");
    return;
  }

  if (ZhuangTaiShiFouBianHua && ShiFouZhengChang()) {
    ZhuangTaiShiFouBianHua = false;
  }

  WhatShouldButtonDo();
  if (musicModeActive || isPlaying) {
    audio.loop();
  }
  delay(1);
  server.handleClient();

  if (videoPlaying) {
    handleVideoPlayback();
    ShangYiCiAnNiuShiJian = millis();
  }

  delay(1);
}
