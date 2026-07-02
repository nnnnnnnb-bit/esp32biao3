# gomoku_with_difficulty.py - 五子棋人机对战（可选难度）
import random
import time

BOARD_SIZE = 15
CELL_SIZE = 16
OFFSET_X = (240 - BOARD_SIZE * CELL_SIZE) // 2
OFFSET_Y = (240 - BOARD_SIZE * CELL_SIZE) // 2

COLOR_BLACK = "0x0000"
COLOR_WHITE = "0xFFFF"
COLOR_RED   = "0xF800"
COLOR_GREEN = "0x07E0"
COLOR_YELLOW= "0xFFE0"
COLOR_CYAN  = "0x07FF"      # 补充定义
COLOR_GRAY  = "0x8410"      # 也可用

PLAYER_COLOR = COLOR_GRAY
AI_COLOR     = COLOR_WHITE
CURSOR_COLOR = COLOR_RED

DIRECTIONS = [(1,0), (0,1), (1,1), (1,-1)]

# 难度选择
difficulty = 1  # 1:Easy, 2:Medium, 3:Hard
difficulty_names = {1:"Easy", 2:"Medium", 3:"Hard"}

class Gomoku:
    def __init__(self, host, diff):
        self.host = host
        self.difficulty = diff
        self.board = [[0]*BOARD_SIZE for _ in range(BOARD_SIZE)]
        self.game_over = False
        self.turn = 1      # 1玩家先走
        self.cursor_x = BOARD_SIZE//2
        self.cursor_y = BOARD_SIZE//2
        self.cmd_list = []

    def add_cmd(self, action, *params):
        self.cmd_list.append((action, list(params)))

    def flush(self):
        if self.cmd_list:
            self.host.batch(self.cmd_list)
            self.cmd_list.clear()

    # ---------- 绘图函数 ----------
    def draw_board(self):
        self.add_cmd('clearScreen', COLOR_BLACK)
        for i in range(BOARD_SIZE):
            x = OFFSET_X + i * CELL_SIZE
            y = OFFSET_Y + i * CELL_SIZE
            self.add_cmd('drawLine', OFFSET_X, y, OFFSET_X + (BOARD_SIZE-1)*CELL_SIZE, y, COLOR_WHITE)
            self.add_cmd('drawLine', x, OFFSET_Y, x, OFFSET_Y + (BOARD_SIZE-1)*CELL_SIZE, COLOR_WHITE)
        star_points = [(7,7)]
        if BOARD_SIZE == 15:
            star_points.extend([(3,3), (11,3), (3,11), (11,11)])
        for x,y in star_points:
            cx = OFFSET_X + x*CELL_SIZE
            cy = OFFSET_Y + y*CELL_SIZE
            self.add_cmd('fillCircle', cx, cy, 3, COLOR_RED)

    def draw_piece(self, x, y, color):
        cx = OFFSET_X + x*CELL_SIZE + CELL_SIZE//2
        cy = OFFSET_Y + y*CELL_SIZE + CELL_SIZE//2
        r = CELL_SIZE//2 - 2
        self.add_cmd('fillCircle', cx, cy, r, color)

    def draw_cursor(self):
        x = OFFSET_X + self.cursor_x * CELL_SIZE
        y = OFFSET_Y + self.cursor_y * CELL_SIZE
        self.add_cmd('drawRect', x, y, CELL_SIZE, CELL_SIZE, CURSOR_COLOR)

    def redraw_all(self):
        self.draw_board()
        for y in range(BOARD_SIZE):
            for x in range(BOARD_SIZE):
                if self.board[y][x] == 1:
                    self.draw_piece(x, y, PLAYER_COLOR)
                elif self.board[y][x] == 2:
                    self.draw_piece(x, y, AI_COLOR)
        self.draw_cursor()
        self.flush()

    # ---------- 棋型评分（单点）----------
    def evaluate_position(self, x, y, player):
        """评估在(x,y)位置下子对player的分数（只考虑player）"""
        if self.board[y][x] != 0:
            return 0
        # 模拟下子
        self.board[y][x] = player
        score = 0
        for dx, dy in DIRECTIONS:
            count = 1
            # 正方向
            for step in range(1,5):
                nx, ny = x + dx*step, y + dy*step
                if nx<0 or nx>=BOARD_SIZE or ny<0 or ny>=BOARD_SIZE: break
                if self.board[ny][nx] == player: count += 1
                else: break
            # 反方向
            for step in range(1,5):
                nx, ny = x - dx*step, y - dy*step
                if nx<0 or nx>=BOARD_SIZE or ny<0 or ny>=BOARD_SIZE: break
                if self.board[ny][nx] == player: count += 1
                else: break
            if count >= 5: score += 100000
            elif count == 4: score += 10000
            elif count == 3: score += 1000
            elif count == 2: score += 100
        self.board[y][x] = 0
        return score

    def get_board_score(self, player):
        """对整个棋盘评估，返回player的总分（所有空位评分之和）"""
        total = 0
        for y in range(BOARD_SIZE):
            for x in range(BOARD_SIZE):
                if self.board[y][x] == 0:
                    total += self.evaluate_position(x, y, player)
        return total

    # ---------- 核心游戏逻辑 ----------
    def is_win(self, x, y, player):
        for dx, dy in DIRECTIONS:
            count = 1
            for step in range(1,5):
                nx, ny = x + dx*step, y + dy*step
                if nx<0 or nx>=BOARD_SIZE or ny<0 or ny>=BOARD_SIZE: break
                if self.board[ny][nx] == player: count += 1
                else: break
            for step in range(1,5):
                nx, ny = x - dx*step, y - dy*step
                if nx<0 or nx>=BOARD_SIZE or ny<0 or ny>=BOARD_SIZE: break
                if self.board[ny][nx] == player: count += 1
                else: break
            if count >= 5: return True
        return False

    def is_full(self):
        for y in range(BOARD_SIZE):
            for x in range(BOARD_SIZE):
                if self.board[y][x] == 0:
                    return False
        return True

    def place_piece(self, x, y, player):
        """下子，返回是否胜利或平局"""
        if self.board[y][x] != 0:
            return False
        self.board[y][x] = player
        self.draw_piece(x, y, PLAYER_COLOR if player==1 else AI_COLOR)
        self.flush()
        if self.is_win(x, y, player):
            self.game_over = True
            winner = "你赢了!" if player==1 else "你输了!"
            self.add_cmd('fillRect', 40, 100, 160, 50, COLOR_BLACK)
            self.add_cmd('displayText', 60, 115, winner, COLOR_RED, COLOR_BLACK)
            self.add_cmd('displayText', 50, 140, "按下OK重开", COLOR_WHITE, COLOR_BLACK)
            self.flush()
            return True
        if self.is_full():
            self.game_over = True
            self.add_cmd('fillRect', 40, 100, 160, 50, COLOR_BLACK)
            self.add_cmd('displayText', 70, 115, "和棋", COLOR_RED, COLOR_BLACK)
            self.add_cmd('displayText', 50, 140, "按下OK以重开", COLOR_WHITE, COLOR_BLACK)
            self.flush()
            return True
        return False

    # ---------- AI 决策：贪心（Easy）----------
    def ai_move_greedy(self):
        best_score = -1
        best_x, best_y = -1, -1
        for y in range(BOARD_SIZE):
            for x in range(BOARD_SIZE):
                if self.board[y][x] == 0:
                    score = self.evaluate_position(x, y, 2)  # AI进攻
                    score += self.evaluate_position(x, y, 1) * 0.8  # 防守
                    if score > best_score:
                        best_score = score
                        best_x, best_y = x, y
        if best_x != -1:
            self.place_piece(best_x, best_y, 2)
            return True
        return False

    # ---------- AI 决策：极小极大（Medium）----------
    def minimax(self, depth, maximizing_player):
        """返回当前局面对AI的评分（AI最大化）"""
        if depth == 0 or self.game_over:
            # 评估AI的总分（进攻分）减去玩家总分？这里简化为AI总分
            return self.get_board_score(2) - self.get_board_score(1) * 0.5

        if maximizing_player:
            max_eval = -float('inf')
            # 获取候选位置（评分最高的前8个空位）
            candidates = []
            for y in range(BOARD_SIZE):
                for x in range(BOARD_SIZE):
                    if self.board[y][x] == 0:
                        score = self.evaluate_position(x, y, 2) + self.evaluate_position(x, y, 1)*0.6
                        candidates.append((score, x, y))
            candidates.sort(reverse=True)
            candidates = candidates[:8]  # 取前8
            for _, x, y in candidates:
                self.board[y][x] = 2
                eval = self.minimax(depth-1, False)
                self.board[y][x] = 0
                if eval > max_eval:
                    max_eval = eval
                    if depth == 2:  # 保存最佳落子
                        self.best_move = (x, y)
            return max_eval
        else:
            min_eval = float('inf')
            candidates = []
            for y in range(BOARD_SIZE):
                for x in range(BOARD_SIZE):
                    if self.board[y][x] == 0:
                        score = self.evaluate_position(x, y, 1)  # 对手进攻
                        candidates.append((score, x, y))
            candidates.sort(reverse=True)
            candidates = candidates[:8]
            for _, x, y in candidates:
                self.board[y][x] = 1
                eval = self.minimax(depth-1, True)
                self.board[y][x] = 0
                if eval < min_eval:
                    min_eval = eval
            return min_eval

    def ai_move_minimax(self, depth=2):
        self.best_move = None
        self.minimax(depth, True)
        if self.best_move:
            x, y = self.best_move
            self.place_piece(x, y, 2)
            return True
        return False

    # ---------- AI 决策：Alpha-Beta（Hard）----------
    def alphabeta(self, depth, alpha, beta, maximizing_player):
        if depth == 0 or self.game_over:
            return self.get_board_score(2) - self.get_board_score(1) * 0.5

        if maximizing_player:
            max_eval = -float('inf')
            candidates = []
            for y in range(BOARD_SIZE):
                for x in range(BOARD_SIZE):
                    if self.board[y][x] == 0:
                        score = self.evaluate_position(x, y, 2) + self.evaluate_position(x, y, 1)*0.6
                        candidates.append((score, x, y))
            candidates.sort(reverse=True)
            candidates = candidates[:8]
            for _, x, y in candidates:
                self.board[y][x] = 2
                eval = self.alphabeta(depth-1, alpha, beta, False)
                self.board[y][x] = 0
                if eval > max_eval:
                    max_eval = eval
                    if depth == 3:  # 根深度保存最佳落子
                        self.best_move = (x, y)
                alpha = max(alpha, eval)
                if beta <= alpha:
                    break
            return max_eval
        else:
            min_eval = float('inf')
            candidates = []
            for y in range(BOARD_SIZE):
                for x in range(BOARD_SIZE):
                    if self.board[y][x] == 0:
                        score = self.evaluate_position(x, y, 1)
                        candidates.append((score, x, y))
            candidates.sort(reverse=True)
            candidates = candidates[:8]
            for _, x, y in candidates:
                self.board[y][x] = 1
                eval = self.alphabeta(depth-1, alpha, beta, True)
                self.board[y][x] = 0
                if eval < min_eval:
                    min_eval = eval
                beta = min(beta, eval)
                if beta <= alpha:
                    break
            return min_eval

    def ai_move_alphabeta(self, depth=3):
        self.best_move = None
        self.alphabeta(depth, -float('inf'), float('inf'), True)
        if self.best_move:
            x, y = self.best_move
            self.place_piece(x, y, 2)
            return True
        return False

    # ---------- AI 统一接口 ----------
    def ai_move(self):
        if self.difficulty == 1:
            return self.ai_move_greedy()
        elif self.difficulty == 2:
            return self.ai_move_minimax(depth=2)
        elif self.difficulty == 3:
            return self.ai_move_alphabeta(depth=3)
        else:
            return self.ai_move_greedy()

    # ---------- 游戏主循环 ----------
    def restart(self):
        self.__init__(self.host, self.difficulty)
        self.run()

    def run(self):
        self.redraw_all()
        if self.turn == 2:
            self.ai_move()
            self.turn = 1
            self.redraw_all()

        while not self.game_over:
            btn = self.host.get_button()
            if btn == "CANCEL":
                self.host.clear_screen(COLOR_BLACK)
                return
            elif btn == "OK" and self.game_over:
                self.restart()
                return
            elif btn == "UP":
                self.cursor_y = max(0, self.cursor_y - 1)
                self.redraw_all()
            elif btn == "DOWN":
                self.cursor_y = min(BOARD_SIZE-1, self.cursor_y + 1)
                self.redraw_all()
            elif btn == "LEFT":
                self.cursor_x = max(0, self.cursor_x - 1)
                self.redraw_all()
            elif btn == "RIGHT":
                self.cursor_x = min(BOARD_SIZE-1, self.cursor_x + 1)
                self.redraw_all()
            elif btn == "OK" and not self.game_over and self.turn == 1:
                if self.board[self.cursor_y][self.cursor_x] == 0:
                    self.place_piece(self.cursor_x, self.cursor_y, 1)
                    if not self.game_over:
                        self.ai_move()
                    self.redraw_all()
            time.sleep_ms(50)

# ---------- 难度选择界面 ----------
# 重新实现难度选择（使用单个命令，不依赖 batch）
def select_difficulty(host):
    host.clear_screen(COLOR_BLACK)
    host.display_text(70, 30, "选择难度", COLOR_YELLOW, COLOR_BLACK)
    options = ["初出茅庐", "登堂入室", "宗师"]
    selected = 0
    while True:
        for i, opt in enumerate(options):
            y = 80 + i*30
            # 先清空该行区域
            host.fill_rect(40, y-5, 160, 25, COLOR_BLACK)
            if i == selected:
                host.fill_rect(40, y-5, 160, 25, COLOR_GREEN)
                host.display_text(60, y, opt, COLOR_BLACK, COLOR_GREEN)
            else:
                host.display_text(60, y, opt, COLOR_WHITE, COLOR_BLACK)
        btn = host.get_button()
        if btn == "UP":
            selected = (selected - 1) % 3
        elif btn == "DOWN":
            selected = (selected + 1) % 3
        elif btn == "OK":
            return selected+1  # 1:Easy, 2:Medium, 3:Hard
        elif btn == "CANCEL":
            return 1  # 默认简单
        time.sleep_ms(100)

# 启动
difficulty = select_difficulty(host)
host.clear_screen(COLOR_BLACK)
host.display_text(50, 90, "五子棋", COLOR_CYAN, COLOR_BLACK)
host.display_text(30, 130, "使用方向键移动，OK键落子", COLOR_WHITE, COLOR_BLACK)
host.display_text(50, 160, "按OK键以开始", COLOR_GREEN, COLOR_BLACK)

while True:
    btn = host.get_button()
    if btn == "OK":
        break
    time.sleep_ms(50)

game = Gomoku(host, difficulty)
game.run()
