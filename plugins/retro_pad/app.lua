-- @name Snake Arcade
-- @desc Play Snake live on the 32x8 matrix via browser gamepad

local playing = false
local snake = {}
local dx, dy = 1, 0
local ndx, ndy = 1, 0
local fx, fy = 20, 4
local score = 0

local function spawnFood()
  fx = math.random(0, 31)
  fy = math.random(0, 7)
end

local function startGame()
  snake = {{x=14,y=4},{x=13,y=4},{x=12,y=4}}
  dx, dy, ndx, ndy = 1, 0, 1, 0
  score = 0
  spawnFood()
  playing = true
  clock.takeDisplay(true)
  app.status("Playing! Score: 0")
  app.pub('{"playing":true,"score":0}')
end

function onInit()
  app.everyMs(150)
  app.status("Open Plugin UI to play Snake!")
  app.pub('{"playing":false,"score":0}')
end

function onTick()
  if not playing then return end
  dx, dy = ndx, ndy
  local hx = (snake[1].x + dx) % 32
  local hy = (snake[1].y + dy) % 8
  for i = 1, #snake do
    if snake[i].x == hx and snake[i].y == hy then
      playing = false
      app.status("Game Over! Score: " .. score)
      app.pub('{"playing":false,"score":' .. score .. '}')
      clock.scroll("SCORE " .. score, 38)
      clock.takeDisplay(false)
      return
    end
  end
  table.insert(snake, 1, {x = hx, y = hy})
  if hx == fx and hy == fy then
    score = score + 1
    spawnFood()
    app.status("Score: " .. score)
    app.pub('{"playing":true,"score":' .. score .. '}')
  else
    table.remove(snake)
  end
end

function onRender()
  if not playing then return end
  for _, p in ipairs(snake) do clock.pixel(p.x, p.y, true) end
  if math.floor(millis() / 120) % 2 == 0 then clock.pixel(fx, fy, true) end
end

function onMessage(p)
  if p == "start" then startGame()
  elseif p == "stop" then playing = false; clock.takeDisplay(false); app.pub('{"playing":false,"score":' .. score .. '}'); app.status("Stopped")
  elseif p == "up" and dy == 0 then ndx, ndy = 0, -1
  elseif p == "down" and dy == 0 then ndx, ndy = 0, 1
  elseif p == "left" and dx == 0 then ndx, ndy = -1, 0
  elseif p == "right" and dx == 0 then ndx, ndy = 1, 0 end
end

function onTrigger() startGame() end
function onTap(pin) onMessage("right") end
