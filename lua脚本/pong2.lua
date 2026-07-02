local W, H = 240, 240
local BALL_SIZE = 8
local PADDLE_W = 40
local PADDLE_H = 8
local PADDLE_TOP_Y = 5
local PADDLE_BOTTOM_Y = H - PADDLE_H - 5
local ball_x = (W - BALL_SIZE) / 2
local ball_y = (H - BALL_SIZE) / 2
local ball_dx = 15
local ball_dy = 16
local paddle_x = (W - PADDLE_W) / 2
local score = 0
local game_over = false
math.randomseed(millis())
ball_dx = (math.random(0, 1) * 2 - 1) * 2
ball_dy = (math.random(0, 1) * 2 - 1) * 2
function draw()
    clearScreen(COLOR_BLACK)
    tft:fillRect(ball_x, ball_y, BALL_SIZE, BALL_SIZE, COLOR_RED)
    tft:drawRect(ball_x, ball_y, BALL_SIZE, BALL_SIZE, COLOR_WHITE)
    tft:fillRect(paddle_x, PADDLE_TOP_Y, PADDLE_W, PADDLE_H, COLOR_BLUE)
    tft:drawRect(paddle_x, PADDLE_TOP_Y, PADDLE_W, PADDLE_H, COLOR_WHITE)
    tft:fillRect(paddle_x, PADDLE_BOTTOM_Y, PADDLE_W, PADDLE_H, COLOR_GREEN)  -- 不同颜色区分
    tft:drawRect(paddle_x, PADDLE_BOTTOM_Y, PADDLE_W, PADDLE_H, COLOR_WHITE)
    displayText(5, 5, "Score: " .. score, COLOR_WHITE, COLOR_BLACK)
end
function update()
    ball_x = ball_x + ball_dx
    ball_y = ball_y + ball_dy
    if ball_x <= 0 or ball_x + BALL_SIZE >= W then
        ball_dx = -ball_dx
        ball_x = ball_x + ball_dx
    end
    if ball_y <= PADDLE_TOP_Y + PADDLE_H and ball_y + BALL_SIZE >= PADDLE_TOP_Y then
        if ball_x + BALL_SIZE > paddle_x and ball_x < paddle_x + PADDLE_W then
            ball_dy = -ball_dy
            ball_y = PADDLE_TOP_Y + PADDLE_H
            score = score + 1
            ball_dx = ball_dx * 1.1
            ball_dy = ball_dy * 1.1
        end
    end
    if ball_y + BALL_SIZE >= PADDLE_BOTTOM_Y and ball_y <= PADDLE_BOTTOM_Y + PADDLE_H then
        if ball_x + BALL_SIZE > paddle_x and ball_x < paddle_x + PADDLE_W then
            ball_dy = -ball_dy
            ball_y = PADDLE_BOTTOM_Y - BALL_SIZE
            score = score + 1
            ball_dx = ball_dx * 1.1
            ball_dy = ball_dy * 1.1
        end
    end
    if ball_y < 0 or ball_y + BALL_SIZE > H then
        game_over = true
    end
end
local last_move = millis()
local interval = 20
while not game_over do
    if digitalRead(LEFT) == 0 then
        paddle_x = paddle_x - 4
        if paddle_x < 0 then paddle_x = 0 end
    end
    if digitalRead(RIGHT) == 0 then
        paddle_x = paddle_x + 4
        if paddle_x + PADDLE_W > W then paddle_x = W - PADDLE_W end
    end
    local now = millis()
    if now - last_move > interval then
        update()
        last_move = now
    end
    draw()
    delay(10)
end
clearScreen(COLOR_BLACK)
displayText(80, 100, "GAME OVER", COLOR_RED, COLOR_BLACK)
displayText(80, 130, "Score: " .. score, COLOR_WHITE, COLOR_BLACK)
displayText(80, 160, "Press OK", COLOR_YELLOW, COLOR_BLACK)
while digitalRead(OK) == 1 do delay(50) end