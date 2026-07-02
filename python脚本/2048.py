import random
import time

GRID_SIZE = 4
CELL_SIZE = 50
OFFSET_X = (240 - GRID_SIZE * CELL_SIZE) // 2
OFFSET_Y = (240 - GRID_SIZE * CELL_SIZE) // 2

COLOR_BLACK = "0x0000"
COLOR_WHITE = "0xFFFF"
COLOR_GRAY  = "0x8410"
COLOR_RED   = "0xF800"
COLOR_ORANGE= "0xFD20"
COLOR_YELLOW= "0xFFE0"
COLOR_GREEN = "0x07E0"
COLOR_BLUE  = "0x001F"

# 数字对应的背景色
CELL_COLORS = {
    0: COLOR_GRAY,
    2: "0xEEE4DA",
    4: "0xEDE0C8",
    8: "0xF2B179",
    16: "0xF59563",
    32: "0xF67C5F",
    64: "0xF65E3B",
    128: "0xEDCF72",
    256: "0xEDCC61",
    512: "0xEDC850",
    1024: "0xEDC53F",
    2048: "0xEDC22E"
}

class Game2048:
    def __init__(self, host):
        self.host = host
        self.reset()

    def reset(self):
        self.grid = [[0]*4 for _ in range(4)]
        self.add_random_tile()
        self.add_random_tile()
        self.score = 0
        self.game_over = False
        self.cmd_list = []

    def add_cmd(self, action, *params):
        self.cmd_list.append((action, [str(p) for p in params]))

    def flush(self):
        if self.cmd_list:
            self.host.batch(self.cmd_list)
            self.cmd_list.clear()

    def add_random_tile(self):
        empty = [(i,j) for i in range(4) for j in range(4) if self.grid[i][j]==0]
        if empty:
            i,j = random.choice(empty)
            self.grid[i][j] = 2 if random.random() < 0.9 else 4

    def draw_grid(self):
        self.add_cmd('clearScreen', COLOR_BLACK)
        for i in range(4):
            for j in range(4):
                val = self.grid[i][j]
                x = OFFSET_X + j*CELL_SIZE
                y = OFFSET_Y + i*CELL_SIZE
                color = CELL_COLORS.get(val, COLOR_BLACK)
                self.add_cmd('fillRect', x, y, CELL_SIZE-2, CELL_SIZE-2, color)
                if val != 0:
                    text = str(val)
                    # 粗略计算文本居中
                    text_len = len(text)
                    text_x = x + (CELL_SIZE - text_len*8)//2
                    text_y = y + (CELL_SIZE - 16)//2
                    self.add_cmd('displayText', text_x, text_y, text, COLOR_BLACK, color)
        # 显示分数
        self.add_cmd('displayText', OFFSET_X, OFFSET_Y-25, "Score: "+str(self.score), COLOR_WHITE, COLOR_BLACK)

    def compress(self, row):
        """将一行非零元素向左移动"""
        new_row = [v for v in row if v != 0]
        new_row += [0]*(4 - len(new_row))
        return new_row

    def merge(self, row):
        """合并相邻相同数字，并返回增加的分值"""
        score_gain = 0
        for i in range(3):
            if row[i] != 0 and row[i] == row[i+1]:
                row[i] *= 2
                score_gain += row[i]
                row[i+1] = 0
        return row, score_gain

    def move_left(self):
        new_grid = []
        gain = 0
        for row in self.grid:
            compressed = self.compress(row)
            merged, gain_row = self.merge(compressed)
            compressed2 = self.compress(merged)
            new_grid.append(compressed2)
            gain += gain_row
        self.grid = new_grid
        return gain

    def move_right(self):
        # 先反转行，再左移，再反转
        self.grid = [row[::-1] for row in self.grid]
        gain = self.move_left()
        self.grid = [row[::-1] for row in self.grid]
        return gain

    def move_up(self):
        # 转置后左移
        self.grid = [list(col) for col in zip(*self.grid)]
        gain = self.move_left()
        self.grid = [list(col) for col in zip(*self.grid)]
        return gain

    def move_down(self):
        self.grid = [list(col) for col in zip(*self.grid)]
        gain = self.move_right()
        self.grid = [list(col) for col in zip(*self.grid)]
        return gain

    def is_game_over(self):
        # 有空格则未结束
        for i in range(4):
            for j in range(4):
                if self.grid[i][j] == 0:
                    return False
        # 检查相邻是否有相同数字
        for i in range(4):
            for j in range(4):
                val = self.grid[i][j]
                if j<3 and val == self.grid[i][j+1]:
                    return False
                if i<3 and val == self.grid[i+1][j]:
                    return False
        return True

    def run(self):
        # 启动界面
        self.host.clear_screen(COLOR_BLACK)
        self.host.display_text(80, 90, "2048", COLOR_YELLOW, COLOR_BLACK)
        self.host.display_text(50, 130, "按下OK以开始", COLOR_WHITE, COLOR_BLACK)
        while True:
            btn = self.host.get_button()
            if btn == "OK":
                break
            time.sleep_ms(50)

        self.reset()
        self.draw_grid()
        self.flush()

        while not self.game_over:
            btn = self.host.get_button()
            gain = 0
            moved = False
            if btn == "UP":
                gain = self.move_up()
                moved = True
            elif btn == "DOWN":
                gain = self.move_down()
                moved = True
            elif btn == "LEFT":
                gain = self.move_left()
                moved = True
            elif btn == "RIGHT":
                gain = self.move_right()
                moved = True
            elif btn == "CANCEL":
                return
            elif btn == "OK" and self.game_over:
                self.run()
                return

            if moved:
                if gain > 0:
                    self.score += gain
                self.add_random_tile()
                self.draw_grid()
                self.flush()
                self.game_over = self.is_game_over()
                if self.game_over:
                    self.add_cmd('fillRect', 40, 80, 160, 80, "0x8410")
                    self.add_cmd('displayText', 70, 100, "GAME OVER", COLOR_RED, "0x8410")
                    self.add_cmd('displayText', 55, 125, "OK: restart", COLOR_WHITE, "0x8410")
                    self.add_cmd('displayText', 55, 145, "CANCEL: exit", COLOR_WHITE, "0x8410")
                    self.flush()
                    while True:
                        btn = self.host.get_button()
                        if btn == "OK":
                            self.run()
                            return
                        elif btn == "CANCEL":
                            return
                        time.sleep_ms(50)

            time.sleep_ms(50)

# 启动
game = Game2048(host)
game.run()
host.clear_screen(COLOR_BLACK)
