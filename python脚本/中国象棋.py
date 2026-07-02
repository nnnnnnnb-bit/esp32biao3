# chinese_chess_ultimate.py - 最终稳定版
import time
import random

# ========== 棋盘配置 ==========
BOARD_W = 9          # 列数（交叉点）
BOARD_H = 10         # 行数（交叉点）
CELL_W = 26          # 交叉点水平间距（像素）
CELL_H = 24          # 交叉点垂直间距（像素）
OFFSET_X = (240 - (BOARD_W-1) * CELL_W) // 2
OFFSET_Y = (240 - (BOARD_H-1) * CELL_H) // 2

# ========== 颜色定义 ==========
COLOR_BLACK   = "0x0000"
COLOR_WHITE   = "0xFFFF"
COLOR_RED     = "0xF800"
COLOR_GREEN   = "0x07E0"
COLOR_BLUE    = "0x001F"
COLOR_YELLOW  = "0xFFE0"
COLOR_CYAN    = "0x07FF"
COLOR_GRAY    = "0x8410"
COLOR_TOUMING = "0x1145"   # 透明色（文字背景）

# ========== 棋子显示字符 ==========
PIECE_CHAR = {
    'K':'帅', 'A':'士', 'E':'象', 'H':'马', 'R':'车', 'C':'炮', 'P':'兵',
    'k':'将', 'a':'士', 'e':'象', 'h':'马', 'r':'车', 'c':'炮', 'p':'卒'
}

# ========== 子力价值表（调整后：车 > 炮 > 马）==========
PIECE_VALUE = {
    'K':10000, 'k':10000,
    'R':900,   'r':900,    # 车
    'C':450,   'c':450,    # 炮（略高于马）
    'H':400,   'h':400,    # 马
    'A':100,   'a':100,    # 士
    'E':100,   'e':100,    # 象
    'P':30,    'p':30,     # 兵/卒
}

# ========== 初始棋盘 ==========
INIT_BOARD = [
    ["r","h","e","a","k","a","e","h","r"],
    [" "," "," "," "," "," "," "," "," "],
    [" ","c"," "," "," "," "," ","c"," "],
    ["p"," ","p"," ","p"," ","p"," ","p"],
    [" "," "," "," "," "," "," "," "," "],
    [" "," "," "," "," "," "," "," "," "],
    ["P"," ","P"," ","P"," ","P"," ","P"],
    [" ","C"," "," "," "," "," ","C"," "],
    [" "," "," "," "," "," "," "," "," "],
    ["R","H","E","A","K","A","E","H","R"]
]

# 子力基础价值（开局、中局、残局）
BASE_VALUES = {
    'K': {'k': {'open': 4, 'mid': 4, 'end': 7}},  # 将帅
    'A': {'a': {'open': 2, 'mid': 2, 'end': 2}},   # 士
    'E': {'e': {'open': 2, 'mid': 2, 'end': 3}},   # 象
    'H': {'h': {'open': 4, 'mid': 4.5, 'end': 5}}, # 马
    'R': {'r': {'open': 10, 'mid': 10, 'end': 11}}, # 车
    'C': {'c': {'open': 5, 'mid': 5, 'end': 5}},   # 炮
    'P': {'p': {'open': 1, 'mid': 3, 'end': 5}},   # 兵（红）过河后价值递增
    'p': {'P': {'open': 1, 'mid': 3, 'end': 5}},   # 兵（黑）
}

# 位置系数（中央/边线/角落）
POS_FACTOR = {
    'center': 1.0,
    'edge': 0.8,
    'corner': 0.6
}

# 炮吃子能力修正（基于位置）
CANNON_ATTACK = {
    'center': 13,
    'edge': 14,
    'corner': 15
}

class ChineseChess:
    def __init__(self, host, mode='two_player', difficulty=1):
        self.host = host
        self.mode = mode           # 'two_player' 或 'vs_ai'
        self.difficulty = difficulty  # 1简单,2中等,3困难
        self.board = [row[:] for row in INIT_BOARD]
        self.turn = 'r'            # 红方先走
        self.game_over = False
        self.winner = None
        self.selected = None
        self.cursor_x = 4
        self.cursor_y = 4
        self.cmd_list = []

    # ---------- 批量命令管理 ----------
    def add_cmd(self, action, *params):
        self.cmd_list.append((action, list(params)))
        if len(self.cmd_list) >= 20:
            self.flush()

    def flush(self):
        if not self.cmd_list:
            return
        try:
            self.host.batch(self.cmd_list)
        except Exception as e:
            self.host.print("Batch error: " + str(e))
        self.cmd_list = []
        time.sleep_ms(5)

    # ---------- 绘图函数 ----------
    def draw_board_once(self):
        # 竖线
        for i in range(BOARD_W):
            x = OFFSET_X + i * CELL_W
            self.add_cmd('drawLine', x, OFFSET_Y, x, OFFSET_Y + (BOARD_H-1)*CELL_H, COLOR_WHITE)
        # 横线
        for i in range(BOARD_H):
            y = OFFSET_Y + i * CELL_H
            self.add_cmd('drawLine', OFFSET_X, y, OFFSET_X + (BOARD_W-1)*CELL_W, y, COLOR_WHITE)
        # 楚河汉界文字
        self.add_cmd('displayText', OFFSET_X+80, OFFSET_Y+120, "楚  河", COLOR_YELLOW, COLOR_TOUMING)
        self.add_cmd('displayText', OFFSET_X+80, OFFSET_Y+130, "汉  界", COLOR_YELLOW, COLOR_TOUMING)
        self.flush()

    def draw_piece(self, x, y, piece):
        cx = OFFSET_X + x * CELL_W
        cy = OFFSET_Y + y * CELL_H
        bg = COLOR_WHITE if piece.isupper() else COLOR_GRAY
        self.add_cmd('fillCircle', cx, cy, CELL_W//3, bg)
        self.add_cmd('drawCircle', cx, cy, CELL_W//3, COLOR_BLACK)
        char = PIECE_CHAR.get(piece, '?')
        color = COLOR_RED if piece.isupper() else COLOR_BLACK
        self.add_cmd('displayText', cx-8, cy-8, char, color, COLOR_TOUMING)

    def erase_piece(self, x, y):
        """清除棋子（黑色圆覆盖）"""
        cx = OFFSET_X + x * CELL_W
        cy = OFFSET_Y + y * CELL_H
        self.add_cmd('fillCircle', cx, cy, CELL_W//3, COLOR_BLACK)
        # 重绘该点的十字交叉线（因为背景被圆覆盖了）
        self.add_cmd('drawLine', cx-CELL_W//2, cy, cx+CELL_W//2, cy, COLOR_WHITE)
        self.add_cmd('drawLine', cx, cy-CELL_H//2, cx, cy+CELL_H//2, COLOR_WHITE)

    def draw_cursor(self):
        """绘制绿色光标边框（不填充）"""
        x = OFFSET_X + self.cursor_x * CELL_W - CELL_W//2
        y = OFFSET_Y + self.cursor_y * CELL_H - CELL_H//2
        self.add_cmd('drawRect', x, y, CELL_W, CELL_H, COLOR_GREEN)

    def redraw_all_pieces(self):
        """重绘所有棋子（用于初始化或消息清除后恢复）"""
        for y in range(BOARD_H):
            for x in range(BOARD_W):
                p = self.board[y][x]
                if p != ' ':
                    self.draw_piece(x, y, p)
        self.flush()

    def show_message(self, msg, delay=1000):
        self.add_cmd('fillRect', 30, 100, 180, 40, COLOR_BLACK)
        self.add_cmd('displayText', 50, 110, msg, COLOR_RED, COLOR_TOUMING)
        self.flush()
        time.sleep_ms(delay)
        # 恢复棋盘（全清重绘）
        self.add_cmd('clearScreen', COLOR_BLACK)
        self.flush()
        self.draw_board_once()
        self.redraw_all_pieces()
        self.draw_cursor()
        self.flush()

    # ---------- 规则检测 ----------
    def inside(self, x, y):
        return 0 <= x < BOARD_W and 0 <= y < BOARD_H

    def get_moves(self, x, y):
        """返回从(x,y)位置所有合法走法列表 (tx,ty)"""
        board = self.board          # 局部绑定
        inside = self.inside        # 绑定方法
        piece = board[y][x]
        if piece == ' ':
            return []
        moves = []
        # 将帅
        if piece in ('K','k'):
            for dx,dy in ((0,1),(0,-1),(1,0),(-1,0)):
                nx, ny = x+dx, y+dy
                if not inside(nx,ny): continue
                target = board[ny][nx]
                if target != ' ' and ((piece.isupper() and target.isupper()) or (piece.islower() and target.islower())):
                    continue
                if piece == 'K':
                    if 3 <= nx <= 5 and 7 <= ny <= 9:
                        moves.append((nx,ny))
                else:
                    if 3 <= nx <= 5 and 0 <= ny <= 2:
                        moves.append((nx,ny))
        # 士
        elif piece in ('A','a'):
            for dx,dy in ((1,1),(1,-1),(-1,1),(-1,-1)):
                nx, ny = x+dx, y+dy
                if not inside(nx,ny): continue
                target = board[ny][nx]
                if target != ' ' and ((piece.isupper() and target.isupper()) or (piece.islower() and target.islower())):
                    continue
                if piece == 'A':
                    if 3 <= nx <= 5 and 7 <= ny <= 9:
                        moves.append((nx,ny))
                else:
                    if 3 <= nx <= 5 and 0 <= ny <= 2:
                        moves.append((nx,ny))
        # 象
        elif piece in ('E','e'):
            for dx,dy in ((2,2),(2,-2),(-2,2),(-2,-2)):
                nx, ny = x+dx, y+dy
                if not inside(nx,ny): continue
                mx, my = x+dx//2, y+dy//2
                if board[my][mx] != ' ': continue
                target = board[ny][nx]
                if target != ' ' and ((piece.isupper() and target.isupper()) or (piece.islower() and target.islower())):
                    continue
                if piece == 'E':
                    if ny >= 5: moves.append((nx,ny))
                else:
                    if ny <= 4: moves.append((nx,ny))
        # 马
        elif piece in ('H','h'):
            offsets = [(2,1),(2,-1),(-2,1),(-2,-1),(1,2),(1,-2),(-1,2),(-1,-2)]
            for dx,dy in offsets:
                nx, ny = x+dx, y+dy
                if not inside(nx,ny): continue
                if abs(dx) == 2:
                    mx, my = x+dx//2, y
                else:
                    mx, my = x, y+dy//2
                if board[my][mx] != ' ': continue
                target = board[ny][nx]
                if target != ' ' and ((piece.isupper() and target.isupper()) or (piece.islower() and target.islower())):
                    continue
                moves.append((nx,ny))
        # 车
        elif piece in ('R','r'):
            for dx,dy in ((1,0),(-1,0),(0,1),(0,-1)):
                nx, ny = x+dx, y+dy
                while inside(nx,ny):
                    target = board[ny][nx]
                    if target != ' ':
                        if ((piece.isupper() and target.isupper()) or (piece.islower() and target.islower())):
                            break
                        else:
                            moves.append((nx,ny))
                            break
                    else:
                        moves.append((nx,ny))
                    nx, ny = nx+dx, ny+dy
        # 炮
        elif piece in ('C','c'):
            for dx,dy in ((1,0),(-1,0),(0,1),(0,-1)):
                nx, ny = x+dx, y+dy
                has_cannon = False
                while inside(nx,ny):
                    target = board[ny][nx]
                    if target == ' ':
                        if not has_cannon:
                            moves.append((nx,ny))
                    else:
                        if not has_cannon:
                            has_cannon = True
                        else:
                            if ((piece.isupper() and target.isupper()) or (piece.islower() and target.islower())):
                                break
                            else:
                                moves.append((nx,ny))
                                break
                    nx, ny = nx+dx, ny+dy
        # 兵卒
        elif piece in ('P','p'):
            direction = -1 if piece == 'P' else 1
            nx, ny = x, y+direction
            if inside(nx,ny):
                target = board[ny][nx]
                if target == ' ' or ((piece.isupper() and not target.isupper()) or (piece.islower() and target.isupper())):
                    moves.append((nx,ny))
            if (piece == 'P' and y <= 4) or (piece == 'p' and y >= 5):
                for dx in (-1,1):
                    nx, ny = x+dx, y
                    if inside(nx,ny):
                        target = board[ny][nx]
                        if target == ' ' or ((piece.isupper() and not target.isupper()) or (piece.islower() and target.isupper())):
                            moves.append((nx,ny))
        return moves

    def is_facing_kings(self):
        """检查将帅对面（无棋子相隔）"""
        pos_r = pos_b = None
        for y in range(BOARD_H):
            for x in range(BOARD_W):
                p = self.board[y][x]
                if p == 'K': pos_r = (x,y)
                elif p == 'k': pos_b = (x,y)
        if not pos_r or not pos_b: return False
        if pos_r[0] != pos_b[0]: return False
        x = pos_r[0]
        y1, y2 = pos_r[1], pos_b[1]
        start = min(y1,y2)+1
        end = max(y1,y2)
        for y in range(start, end):
            if self.board[y][x] != ' ': return False
        return True

    def is_in_check(self, color):
        """检测color方是否被将军"""
        king = 'K' if color == 'r' else 'k'
        king_pos = None
        for y in range(BOARD_H):
            for x in range(BOARD_W):
                if self.board[y][x] == king:
                    king_pos = (x, y)
                    break
            if king_pos: break
        if not king_pos: return False
        opp = 'b' if color == 'r' else 'r'
        for y in range(BOARD_H):
            for x in range(BOARD_W):
                p = self.board[y][x]
                if p != ' ' and ((opp == 'r' and p.isupper()) or (opp == 'b' and p.islower())):
                    if king_pos in self.get_moves(x, y):
                        return True
        return False

    def make_move(self, sx, sy, tx, ty):
        piece = self.board[sy][sx]
        target = self.board[ty][tx]
        # 不能吃自己的棋子
        if target != ' ' and ((piece.isupper() and target.isupper()) or (piece.islower() and target.islower())):
            return False
        # 是否轮到该方
        if (self.turn == 'r' and not piece.isupper()) or (self.turn == 'b' and piece.isupper()):
            return False
        # 合法性检测
        if (tx,ty) not in self.get_moves(sx,sy):
            return False
        # 执行移动
        self.board[ty][tx] = piece
        self.board[sy][sx] = ' '
        # 检查是否吃掉对方将帅
        if target == 'k' or target == 'K':
            self.game_over = True
            self.winner = '红方' if piece.isupper() else '黑方'
            self.show_message(f"{self.winner} 胜利！", 2000)
            self.flush()
            return True
        # 检查对将（将帅对面）
        if self.is_facing_kings():
            self.board[sy][sx] = piece
            self.board[ty][tx] = target
            return False
        # 局部刷新
        self.erase_piece(sx, sy)
        self.draw_piece(tx, ty, piece)
        self.flush()
        self.turn = 'b' if self.turn == 'r' else 'r'
        return True

    def is_checkmated(self):
        """当前玩家是否无合法走法（被将死）"""
        for y in range(BOARD_H):
            for x in range(BOARD_W):
                piece = self.board[y][x]
                if piece != ' ' and ((self.turn=='r' and piece.isupper()) or (self.turn=='b' and not piece.isupper())):
                    for tx,ty in self.get_moves(x,y):
                        target = self.board[ty][tx]
                        self.board[ty][tx] = piece
                        self.board[y][x] = ' '
                        ok = not self.is_facing_kings()
                        self.board[y][x] = piece
                        self.board[ty][tx] = target
                        if ok:
                            return False
        return True

    # ---------- 评估函数 ----------
    def get_phase(self):
        """判断当前阶段：0=开局，1=中局，2=残局"""
        # 统计红黑双方强子（车马炮）数量
        red_strong = 0
        black_strong = 0
        for y in range(BOARD_H):
            for x in range(BOARD_W):
                p = self.board[y][x]
                if p in ('R','H','C'):
                    red_strong += 1
                elif p in ('r','h','c'):
                    black_strong += 1
        total_strong = red_strong + black_strong
        # 若已吃子（从第一次吃子开始，需要检测），此处简化：根据强子数判断
        # 开局：强子全在（假设双方各有6个强子，共12个）
        if total_strong >= 10:
            return 'open'
        elif total_strong >= 6:
            return 'mid'
        else:
            return 'end'

    def get_position_type(self, x, y):
        """判断位置类型：中央/边线/角落"""
        if (x == 0 or x == 8) and (y == 0 or y == 9):
            return 'corner'
        elif x == 0 or x == 8 or y == 0 or y == 9:
            return 'edge'
        else:
            return 'center'

    def evaluate(self):
        phase = self.get_phase()
        score = 0
        board = self.board
        get_position_type = self.get_position_type
        for y in range(BOARD_H):
            for x in range(BOARD_W):
                p = board[y][x]
                if p == ' ':
                    continue
                # 获取基础价值
                base_val = 0
                if p.upper() in BASE_VALUES:
                    val_dict = BASE_VALUES[p.upper()][p.lower()]
                    base_val = val_dict.get(phase, val_dict['mid'])  # 默认中局
                else:
                    base_val = PIECE_VALUE.get(p, 0)  # 回退
                # 位置系数
                pos_type = get_position_type(x, y)
                factor = POS_FACTOR[pos_type]
                # 炮的特殊修正：吃子能力
                if p.upper() == 'C':
                    # 炮在中央/边线/角落的吃子能力不同
                    cannon_factor = CANNON_ATTACK[pos_type] / 13.0  # 以中央13为基准
                    base_val *= cannon_factor
                # 兵/卒过河增值（红兵过河为y<=4，黑卒过河为y>=5）
                if p == 'P' and y <= 4:
                    base_val += 2  # 过河兵加2分
                elif p == 'p' and y >= 5:
                    base_val += 2
                # 最终价值 = 基础价值 * 位置系数
                val = base_val * factor
                # 攻击惩罚
                threatened = False
                opp = 'b' if p.isupper() else 'r'
                for yy in range(BOARD_H):
                    for xx in range(BOARD_W):
                        pp = board[yy][xx]
                        if pp != ' ' and ((opp == 'r' and pp.isupper()) or (opp == 'b' and pp.islower())):
                            if (x, y) in self.get_moves(xx, yy):
                                threatened = True
                                break
                    if threatened:
                        break
                if threatened:
                    val *= 0.7  # 被攻击时价值打7折
                # 累加（红方正，黑方负）
                if p.isupper():
                    score += val
                else:
                    score -= val
        return score

    # ---------- AI 走法生成 ----------
    def get_all_moves(self, color):
        moves = []
        for y in range(BOARD_H):
            for x in range(BOARD_W):
                p = self.board[y][x]
                if p != ' ' and ((color=='r' and p.isupper()) or (color=='b' and not p.isupper())):
                    for tx,ty in self.get_moves(x,y):
                        moves.append(((x,y),(tx,ty)))
        return moves

    def alphabeta(self, depth, alpha, beta, maximizing):
        if depth == 0 or self.is_checkmated():
            return self.evaluate()
        moves = self.get_all_moves('r' if maximizing else 'b')
        if not moves:
            return self.evaluate()
        # 启发式排序：吃子优先
        moves.sort(key=lambda m: PIECE_VALUE.get(self.board[m[1][1]][m[1][0]].upper(), 0), reverse=True)
        if maximizing:
            value = -float('inf')
            for (sx,sy),(tx,ty) in moves:
                piece = self.board[sy][sx]
                target = self.board[ty][tx]
                self.board[ty][tx] = piece
                self.board[sy][sx] = ' '
                val = self.alphabeta(depth-1, alpha, beta, False)
                self.board[sy][sx] = piece
                self.board[ty][tx] = target
                if val > value:
                    value = val
                alpha = max(alpha, value)
                if beta <= alpha:
                    break
            return value
        else:
            value = float('inf')
            for (sx,sy),(tx,ty) in moves:
                piece = self.board[sy][sx]
                target = self.board[ty][tx]
                self.board[ty][tx] = piece
                self.board[sy][sx] = ' '
                val = self.alphabeta(depth-1, alpha, beta, True)
                self.board[sy][sx] = piece
                self.board[ty][tx] = target
                if val < value:
                    value = val
                beta = min(beta, value)
                if beta <= alpha:
                    break
            return value

    # ---------- AI 决策 ----------
    def ai_move(self):
        self.show_message("AI 思考中...", 300)
        moves = self.get_all_moves('b')
        if not moves:
            self.host.print("AI: No moves")
            return

        if self.difficulty == 1:   # 简单：贪心
            best_move = None
            best_val = float('inf')
            for move in moves:
                (sx,sy),(tx,ty) = move
                piece = self.board[sy][sx]
                target = self.board[ty][tx]
                self.board[ty][tx] = piece
                self.board[sy][sx] = ' '
                score = self.evaluate()
                self.board[sy][sx] = piece
                self.board[ty][tx] = target
                if score < best_val:
                    best_val = score
                    best_move = move
            if best_move:
                (sx,sy),(tx,ty) = best_move
                self.make_move(sx, sy, tx, ty)
        elif self.difficulty == 2:   # 中等：Alpha-Beta 深度1
            best_move = None
            best_val = float('inf')
            for move in moves:
                (sx,sy),(tx,ty) = move
                piece = self.board[sy][sx]
                target = self.board[ty][tx]
                self.board[ty][tx] = piece
                self.board[sy][sx] = ' '
                score = self.alphabeta(1, -float('inf'), float('inf'), True)
                self.board[sy][sx] = piece
                self.board[ty][tx] = target
                if score < best_val:
                    best_val = score
                    best_move = move
            if best_move:
                (sx,sy),(tx,ty) = best_move
                self.make_move(sx, sy, tx, ty)
        else:   # 困难：Alpha-Beta 深度2
            best_move = None
            best_val = float('inf')
            for move in moves:
                (sx,sy),(tx,ty) = move
                piece = self.board[sy][sx]
                target = self.board[ty][tx]
                self.board[ty][tx] = piece
                self.board[sy][sx] = ' '
                score = self.alphabeta(2, -float('inf'), float('inf'), True)
                self.board[sy][sx] = piece
                self.board[ty][tx] = target
                if score < best_val:
                    best_val = score
                    best_move = move
            if best_move:
                (sx,sy),(tx,ty) = best_move
                self.make_move(sx, sy, tx, ty)
        self.draw_cursor()
        self.flush()

    # ---------- 主循环 ----------
    def run(self):
        self.add_cmd('clearScreen', COLOR_BLACK)
        self.flush()
        self.draw_board_once()
        self.redraw_all_pieces()
        self.draw_cursor()
        self.flush()

        while not self.game_over:
            btn = self.host.get_button()
            if btn == "CANCEL":
                self.add_cmd('clearScreen', COLOR_BLACK)
                self.flush()
                return
            elif btn in ("UP","DOWN","LEFT","RIGHT"):
                # 擦除旧光标（用黑色矩形边框）
                old_x = self.cursor_x
                old_y = self.cursor_y
                old_rect_x = OFFSET_X + old_x * CELL_W - CELL_W//2
                old_rect_y = OFFSET_Y + old_y * CELL_H - CELL_H//2
                self.add_cmd('drawRect', old_rect_x, old_rect_y, CELL_W, CELL_H, COLOR_BLACK)
                # 移动光标
                if btn == "UP": self.cursor_y = max(0, self.cursor_y-1)
                elif btn == "DOWN": self.cursor_y = min(BOARD_H-1, self.cursor_y+1)
                elif btn == "LEFT": self.cursor_x = max(0, self.cursor_x-1)
                elif btn == "RIGHT": self.cursor_x = min(BOARD_W-1, self.cursor_x+1)
                self.draw_cursor()
                self.flush()
                continue
            elif btn == "OK":
                if self.selected is None:
                    piece = self.board[self.cursor_y][self.cursor_x]
                    if piece != ' ' and ((self.turn=='r' and piece.isupper()) or (self.turn=='b' and not piece.isupper())):
                        self.selected = (self.cursor_x, self.cursor_y)
                        cx = OFFSET_X + self.cursor_x * CELL_W
                        cy = OFFSET_Y + self.cursor_y * CELL_H
                        self.add_cmd('drawCircle', cx, cy, CELL_W//3+2, COLOR_RED)
                        self.flush()
                else:
                    sx, sy = self.selected
                    cx = OFFSET_X + sx * CELL_W
                    cy = OFFSET_Y + sy * CELL_H
                    self.add_cmd('drawCircle', cx, cy, CELL_W//3+2, COLOR_BLACK)
                    self.flush()
                    if self.make_move(sx, sy, self.cursor_x, self.cursor_y):
                        self.selected = None
                        self.draw_cursor()
                        self.flush()
                        if self.is_checkmated():
                            self.game_over = True
                            self.winner = '红方' if self.turn == 'b' else '黑方'
                            self.show_message(f"{self.winner} 胜利！", 2000)
                        else:
                            if self.mode == 'vs_ai' and self.turn == 'b' and not self.game_over:
                                self.ai_move()
                                if self.is_checkmated():
                                    self.game_over = True
                                    self.winner = '红方' if self.turn == 'b' else '黑方'
                                    self.show_message(f"{self.winner} 胜利！", 2000)
                    else:
                        self.selected = None
                        self.show_message("非法移动", 800)
                        self.draw_cursor()
                        self.flush()
            time.sleep_ms(50)

        self.add_cmd('clearScreen', COLOR_BLACK)
        self.flush()

# ========== 模式与难度选择界面 ==========
def select_mode_and_difficulty(host):
    options_mode = ["双人对战", "人机对战"]
    selected = 0
    while True:
        host.clear_screen(COLOR_BLACK)
        host.display_text(70, 30, "Select Mode", COLOR_YELLOW, COLOR_BLACK)
        for i, opt in enumerate(options_mode):
            y = 80 + i*40
            if i == selected:
                host.fill_rect(40, y-5, 160, 30, COLOR_GREEN)
                host.display_text(60, y, opt, COLOR_BLACK, COLOR_GREEN)
            else:
                host.display_text(60, y, opt, COLOR_WHITE, COLOR_BLACK)
        btn = host.get_button()
        if btn == "UP":
            selected = (selected-1) % 2
        elif btn == "DOWN":
            selected = (selected+1) % 2
        elif btn == "OK":
            mode = 'two_player' if selected == 0 else 'vs_ai'
            break
        elif btn == "CANCEL":
            mode = 'two_player'
            break
        time.sleep_ms(100)
    difficulty = 1
    if mode == 'vs_ai':
        options_diff = ["简单", "中等", "困难"]
        selected = 0
        while True:
            host.clear_screen(COLOR_BLACK)
            host.display_text(70, 30, "Select Difficulty", COLOR_YELLOW, COLOR_BLACK)
            for i, opt in enumerate(options_diff):
                y = 80 + i*40
                if i == selected:
                    host.fill_rect(40, y-5, 160, 30, COLOR_GREEN)
                    host.display_text(60, y, opt, COLOR_BLACK, COLOR_GREEN)
                else:
                    host.display_text(60, y, opt, COLOR_WHITE, COLOR_BLACK)
            btn = host.get_button()
            if btn == "UP":
                selected = (selected-1) % 3
            elif btn == "DOWN":
                selected = (selected+1) % 3
            elif btn == "OK":
                difficulty = selected + 1
                break
            elif btn == "CANCEL":
                difficulty = 1
                break
            time.sleep_ms(100)
    return mode, difficulty

# ========== 启动 ==========
mode, difficulty = select_mode_and_difficulty(host)
host.clear_screen(COLOR_BLACK)
host.display_text(50, 90, "中国象棋", COLOR_CYAN, COLOR_BLACK)
host.display_text(50, 130, "按下OK以开始", COLOR_WHITE, COLOR_BLACK)
while True:
    btn = host.get_button()
    if btn == "OK":
        break
    time.sleep_ms(50)

game = ChineseChess(host, mode, difficulty)
game.run()