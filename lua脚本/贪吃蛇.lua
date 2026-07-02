local W, H = 20, 15
local CS = 12
local BX = (240 - W*CS)/2
local BY = 10
local COLORS = { COLOR_RED, COLOR_GREEN, COLOR_BLUE }
local snake = { 100, 99, 98 }
local dir = 1
local food = 0
local score = 0
local game_over = false
function gen_food()
    local max_try = 1000
    while max_try > 0 do
        local f = math.random(0, W*H-1)
        local ok = true
        for i = 1, #snake do
            if snake[i] == f then ok = false; break end
        end
        if ok then food = f; return end
        max_try = max_try - 1
    end
    game_over = true
end
function move()
    local head = snake[1]
    local new_head
    if dir == 0 then new_head = head - W
    elseif dir == 1 then new_head = head + 1
    elseif dir == 2 then new_head = head + W
    else new_head = head - 1 end
    if (dir == 1 and head % W == W-1) or (dir == 3 and head % W == 0) then
        game_over = true; return
    end
    if new_head < 0 or new_head >= W*H then game_over = true; return end
    local ate = (new_head == food)
    table.insert(snake, 1, new_head)
    if ate then
        score = score + 1
        gen_food()
    else
        table.remove(snake)
    end
    for i = 2, #snake do
        if snake[i] == new_head then game_over = true; break end
    end
end
function draw()
    clearScreen(COLOR_BLACK)
    tft:drawRect(BX, BY, W*CS, H*CS, COLOR_WHITE)
    for i, v in ipairs(snake) do
        local x = (v % W) * CS + BX
        local y = (v / W) * CS + BY
        local color = (i == 1) and COLOR_GREEN or COLOR_WHITE
        tft:fillRect(x, y, CS-1, CS-1, color)
        tft:drawRect(x, y, CS-1, CS-1, COLOR_WHITE)
    end
    if food then
        local fx = (food % W) * CS + BX
        local fy = (food / W) * CS + BY
        tft:fillRect(fx, fy, CS-1, CS-1, COLOR_RED)
        tft:drawRect(fx, fy, CS-1, CS-1, COLOR_WHITE)
    end
    displayText(5, 0, "Score:"..score, COLOR_WHITE, COLOR_BLACK)
end
math.randomseed(millis())
gen_food()
local last_move = millis()
local interval = 300
while not game_over do
    if digitalRead(UP) == 0 and dir ~= 2 then dir = 0 end
    if digitalRead(DOWN) == 0 and dir ~= 0 then dir = 2 end
    if digitalRead(LEFT) == 0 and dir ~= 1 then dir = 3 end
    if digitalRead(RIGHT) == 0 and dir ~= 3 then dir = 1 end
    local now = millis()
    if now - last_move > interval then
        move()
        last_move = now
    end
    draw()
    delay(20)
end
clearScreen(COLOR_BLACK)
displayText(80, 100, "GAME OVER", COLOR_RED, COLOR_BLACK)
displayText(80, 130, "Score:"..score, COLOR_WHITE, COLOR_BLACK)
displayText(80, 160, "Press OK", COLOR_YELLOW, COLOR_BLACK)
while digitalRead(OK) == 1 do delay(50) end