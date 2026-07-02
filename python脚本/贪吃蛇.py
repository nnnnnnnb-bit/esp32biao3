import random
import time

FIELD_W = 12          # 网格宽度（格子数）
FIELD_H = 12          # 网格高度
CELL_SIZE = 18        # 格子像素大小
OFFSET_X = (240 - FIELD_W * CELL_SIZE) // 2
OFFSET_Y = (240 - FIELD_H * CELL_SIZE) // 2

COLOR_BLACK = "0x0000"
COLOR_WHITE = "0xFFFF"
COLOR_GREEN = "0x07E0"
COLOR_RED   = "0xF800"
COLOR_BLUE  = "0x001F"

class Snake:
    def __init__(self, host):
        self.host = host
        self.reset()

    def reset(self):
        self.body = [(FIELD_W//2, FIELD_H//2)]  # 初始位置
        self.direction = (1, 0)                 # 初始向右
        self.food = self._random_food()
        self.score = 0
        self.game_over = False
        self.paused = False
        self.cmd_list = []

    def _random_food(self):
        while True:
            pos = (random.randint(0, FIELD_W-1), random.randint(0, FIELD_H-1))
            if pos not in self.body:
                return pos

    def add_cmd(self, action, *params):
        self.cmd_list.append((action, [str(p) for p in params]))

    def flush(self):
        if self.cmd_list:
            self.host.batch(self.cmd_list)
            self.cmd_list.clear()

    def draw_cell(self, x, y, color):
        self.add_cmd('fillRect', OFFSET_X + x*CELL_SIZE, OFFSET_Y + y*CELL_SIZE, CELL_SIZE, CELL_SIZE, color)

    def draw(self):
        # 清屏并绘制网格线（可选）
        self.add_cmd('clearScreen', COLOR_BLACK)
        # 绘制食物
        self.draw_cell(self.food[0], self.food[1], COLOR_RED)
        # 绘制蛇身
        for seg in self.body:
            self.draw_cell(seg[0], seg[1], COLOR_GREEN)
        # 分数
        self.add_cmd('displayText', OFFSET_X, OFFSET_Y-25, "Score: "+str(self.score), COLOR_WHITE, COLOR_BLACK)

    def move(self):
        head = self.body[0]
        new_head = (head[0] + self.direction[0], head[1] + self.direction[1])
        # 边界碰撞
        if (new_head[0] < 0 or new_head[0] >= FIELD_W or
            new_head[1] < 0 or new_head[1] >= FIELD_H):
            self.game_over = True
            return
        # 自身碰撞（注意：吃到食物时尾部未弹出，需特殊处理）
        if new_head in self.body and new_head != self.body[-1]:
            self.game_over = True
            return

        self.body.insert(0, new_head)
        if new_head == self.food:
            self.score += 1
            self.food = self._random_food()
        else:
            self.body.pop()

    def change_direction(self, new_dir):
        # 禁止反向
        if (new_dir[0] != -self.direction[0] or new_dir[1] != -self.direction[1]):
            self.direction = new_dir

    def run(self):
        # 启动界面
        self.host.clear_screen(COLOR_BLACK)
        self.host.display_text(80, 90, "Snake", COLOR_GREEN, COLOR_BLACK)
        self.host.display_text(50, 130, "Press OK to start", COLOR_WHITE, COLOR_BLACK)
        while True:
            btn = self.host.get_button()
            if btn == "OK":
                break
            time.sleep_ms(50)

        self.reset()
        self.draw()
        self.flush()
        last_move_time = time.ticks_ms()
        move_interval = 200   # 毫秒

        while not self.game_over:
            btn = self.host.get_button()
            if btn == "UP":
                self.change_direction((0, -1))
            elif btn == "DOWN":
                self.change_direction((0, 1))
            elif btn == "LEFT":
                self.change_direction((-1, 0))
            elif btn == "RIGHT":
                self.change_direction((1, 0))
            elif btn == "CANCEL":
                return
            elif btn == "OK":
                self.paused = not self.paused

            if not self.paused:
                now = time.ticks_ms()
                if now - last_move_time >= move_interval:
                    self.move()
                    last_move_time = now
                    self.draw()
                    self.flush()
                    if self.game_over:
                        # 显示游戏结束
                        self.add_cmd('fillRect', 40, 80, 160, 80, "0x8410")
                        self.add_cmd('displayText', 70, 100, "GAME OVER", COLOR_RED, "0x8410")
                        self.add_cmd('displayText', 55, 125, "OK: restart", COLOR_WHITE, "0x8410")
                        self.add_cmd('displayText', 55, 145, "CANCEL: exit", COLOR_WHITE, "0x8410")
                        self.flush()
                        # 等待重启或退出
                        while True:
                            btn = self.host.get_button()
                            if btn == "OK":
                                self.run()
                                return
                            elif btn == "CANCEL":
                                return
                            time.sleep_ms(50)
            else:
                # 暂停时显示提示
                self.add_cmd('fillRect', 80, 100, 80, 30, "0x8410")
                self.add_cmd('displayText', 95, 115, "PAUSED", COLOR_YELLOW, "0x8410")
                self.flush()
                time.sleep_ms(100)

# 启动
game = Snake(host)
game.run()
host.clear_screen(COLOR_BLACK)
