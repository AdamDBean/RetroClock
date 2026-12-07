-- @name Visual Kitchen Timer
-- @desc Tap to start/cancel a visual progress timer on the LED display
-- @input minutes number "Duration (Minutes)" "5"
-- @input label text "Finish Alert Text" "TIMER DONE!"

local running = false
local startMs = 0
local durMs = 300000

local function formatLeft(ms)
  local sec = math.max(0, math.ceil(ms / 1000))
  local m = math.floor(sec / 60)
  local s = sec % 60
  return string.format("%d:%02d", m, s)
end

function onInit()
  app.everyMs(250)
  app.status("Tap or Trigger to start timer")
end

function onTick()
  if not running then return end
  local elapsed = millis() - startMs
  if elapsed >= durMs then
    running = false
    app.status("Done!")
    clock.scroll(app.cfg("label"), 38)
    clock.takeDisplay(false)
  else
    app.status("Remaining: " .. formatLeft(durMs - elapsed))
  end
end

function onRender()
  if not running then return end
  local left = math.max(0, durMs - (millis() - startMs))
  local txt = formatLeft(left)
  local x = math.floor((32 - clock.textWidth(txt)) / 2)
  clock.drawText(txt, x, 0)
  local px = math.floor((left / durMs) * 32)
  for i = 0, math.min(31, px) do
    clock.pixel(i, 7, true)
  end
end

function onTrigger()
  if running then
    running = false
    clock.scroll("CANCELLED", 40)
    clock.takeDisplay(false)
    app.status("Cancelled")
  else
    durMs = math.max(10, math.floor((tonumber(app.cfg("minutes")) or 5) * 60)) * 1000
    startMs = millis()
    running = true
    clock.takeDisplay(true)
    app.status("Running " .. formatLeft(durMs))
  end
end

function onTap(pin) onTrigger() end
