# tetris_batch_fixed.py
import random
import time

FIELD_W = 10
FIELD_H = 12
CELL_SIZE = 20
OFFSET_X = (240 - FIELD_W * CELL_SIZE) // 2
OFFSET_Y = (240 - FIELD_H * CELL_SIZE) // 2

COLOR_BLACK = "0x0000"
COLOR_WHITE = "0xFFFF"
COLOR_RED   = "0xF800"
COLOR_GREEN = "0x07E0"
COLOR_BLUE  = "0x001F"
COLOR_CYAN  = "0x07FF"
COLOR_YELLOW= "0xFFE0"
COLOR_PURPLE= "0xF81F"
COLOR_ORANGE= "0xFD20"

SHAPES = [
    [[1,1,1,1]],
    [[1,1],[1,1]],
    [[0,1,0],[1,1,1]],
    [[1,0,0],[1,1,1]],
    [[0,0,1],[1,1,1]],
    [[0,1,1],[1,1,0]],
    [[1,1,0],[0,1,1]]
]
SHAPE_COLORS = [COLOR_CYAN, COLOR_YELLOW, COLOR_PURPLE, COLOR_ORANGE, COLOR_BLUE, COLOR_GREEN, COLOR_RED]
SCORES = {1:100, 2:300, 3:500, 4:800}

class Tetris:
    def __init__(self, host):
        self.host = host
        self.field = [[0]*FIELD_W for _ in range(FIELD_H)]
        self.score = 0
        self.game_over = False
        self.paused = False
        self.current_piece = None
        self.current_x = 0
        self.current_y = 0
        self.fall_interval = 400
        self.last_fall_time = 0
        self.cmd_list = []

    def add_cmd(self, action, *params):
        self.cmd_list.append((action, list(params)))

    def flush(self):
        if self.cmd_list:
            self.host.batch(self.cmd_list)
            self.cmd_list.clear()

    def draw_cell(self, x, y, color):
        self.add_cmd('fillRect', OFFSET_X + x*CELL_SIZE, OFFSET_Y + y*CELL_SIZE, CELL_SIZE, CELL_SIZE, color)

    def draw_piece_at(self, x, y, piece, color):
        shape = SHAPES[piece]
        for row_idx, row in enumerate(shape):
            for col_idx, cell in enumerate(row):
                if cell:
                    self.draw_cell(x + col_idx, y + row_idx, color)

    def draw_field(self):
        for y in range(FIELD_H):
            x = 0
            while x < FIELD_W:
                if self.field[y][x]:
                    color = self.field[y][x]
                    start = x
                    while x < FIELD_W and self.field[y][x] == color:
                        x += 1
                    self.add_cmd('fillRect', OFFSET_X + start*CELL_SIZE, OFFSET_Y + y*CELL_SIZE,
                                 (x-start)*CELL_SIZE, CELL_SIZE, color)
                else:
                    x += 1

    def draw_score(self):
        self.add_cmd('fillRect', OFFSET_X, OFFSET_Y-25, 100, 20, COLOR_BLACK)
        self.add_cmd('displayText', OFFSET_X, OFFSET_Y-25, "Score: " + str(self.score), COLOR_WHITE, COLOR_BLACK)

    def draw_game_over(self):
        self.add_cmd('fillRect', 40, 80, 160, 80, "0x8410")
        self.add_cmd('displayText', 70, 100, "GAME OVER", COLOR_RED, "0x8410")
        self.add_cmd('displayText', 55, 125, "OK: restart", COLOR_WHITE, "0x8410")
        self.add_cmd('displayText', 55, 145, "CANCEL: exit", COLOR_WHITE, "0x8410")

    def draw_pause(self):
        self.add_cmd('fillRect', 70, 100, 100, 40, "0x8410")
        self.add_cmd('displayText', 95, 115, "PAUSED", COLOR_YELLOW, "0x8410")

    def redraw_all(self):
        self.add_cmd('clearScreen', COLOR_BLACK)
        self.draw_field()
        self.draw_piece_at(self.current_x, self.current_y, self.current_piece, SHAPE_COLORS[self.current_piece])
        self.draw_score()
        if self.game_over:
            self.draw_game_over()
        elif self.paused:
            self.draw_pause()

    # ---------- 游戏逻辑 ----------
    def new_piece(self):
        self.current_piece = random.randint(0, len(SHAPES)-1)
        self.current_x = FIELD_W // 2 - len(SHAPES[self.current_piece][0]) // 2
        self.current_y = 0
        if self.collision():
            self.game_over = True

    def collision(self):
        shape = SHAPES[self.current_piece]
        for y, row in enumerate(shape):
            for x, cell in enumerate(row):
                if cell:
                    nx = self.current_x + x
                    ny = self.current_y + y
                    if nx < 0 or nx >= FIELD_W or ny >= FIELD_H:
                        return True
                    if ny >= 0 and self.field[ny][nx]:
                        return True
        return False

    def merge(self):
        shape = SHAPES[self.current_piece]
        color = SHAPE_COLORS[self.current_piece]
        for y, row in enumerate(shape):
            for x, cell in enumerate(row):
                if cell:
                    nx = self.current_x + x
                    ny = self.current_y + y
                    if 0 <= ny < FIELD_H:
                        self.field[ny][nx] = color
        self.clear_lines()
        self.new_piece()
        self.redraw_all()
        self.flush()

    def clear_lines(self):
        lines_cleared = 0
        y = FIELD_H - 1
        while y >= 0:
            if all(self.field[y]):
                del self.field[y]
                self.field.insert(0, [0]*FIELD_W)
                lines_cleared += 1
                y += 1
            y -= 1
        if lines_cleared:
            self.score += SCORES.get(lines_cleared, 500)
            new_interval = max(200, 400 - (self.score // 500) * 30)
            self.fall_interval = new_interval

    def move(self, dx, dy):
        self.current_x += dx
        self.current_y += dy
        if self.collision():
            self.current_x -= dx
            self.current_y -= dy
            if dy == 1:
                self.merge()
            return False
        return True

    def rotate(self):
        shape = SHAPES[self.current_piece]
        rotated = [list(row) for row in zip(*shape[::-1])]
        old = SHAPES[self.current_piece]
        SHAPES[self.current_piece] = rotated
        if self.collision():
            SHAPES[self.current_piece] = old
            return False
        else:
            # 边界修正
            while self.current_x < 0:
                self.current_x += 1
            while self.current_x + len(rotated[0]) > FIELD_W:
                self.current_x -= 1
            while self.current_y < 0:
                self.current_y += 1
            return True

    def hard_drop(self):
        while self.move(0, 1):
            pass

    # ---------- 主循环 ----------
    def run(self):
        self.new_piece()
        self.last_fall_time = time.ticks_ms()
        self.redraw_all()
        self.flush()

        while True:
            btn = self.host.get_button()
            need_redraw = False

            if btn:
                if btn == "LEFT":
                    if self.move(-1, 0):
                        need_redraw = True
                elif btn == "RIGHT":
                    if self.move(1, 0):
                        need_redraw = True
                elif btn == "DOWN":
                    if self.move(0, 1):
                        need_redraw = True
                elif btn == "UP":
                    if self.rotate():
                        need_redraw = True
                elif btn == "OK":
                    if self.game_over:
                        self.__init__(self.host)
                        self.run()
                        return
                    else:
                        self.paused = not self.paused
                        self.last_fall_time = time.ticks_ms()
                        need_redraw = True
                elif btn == "CANCEL":
                    self.host.clear_screen(COLOR_BLACK)
                    return

            if not self.paused and not self.game_over:
                now = time.ticks_ms()
                if now - self.last_fall_time >= self.fall_interval:
                    self.move(0, 1)
                    self.last_fall_time = now
                    need_redraw = True

            if need_redraw:
                self.redraw_all()
                self.flush()
                need_redraw = False

            time.sleep_ms(100)

# 启动界面
host.clear_screen(COLOR_BLACK)
host.display_text(80, 90, "Tetris", COLOR_CYAN, COLOR_BLACK)
host.display_text(50, 130, "Press OK to start", COLOR_WHITE, COLOR_BLACK)

while True:
    btn = host.get_button()
    if btn == "OK":
        break
    time.sleep_ms(50)

game = Tetris(host)
game.run()
