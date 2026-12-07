-- @name Event Countdown & Holidays
-- @desc Standalone custom event & holiday countdown (replaces legacy C++ feature)
-- @input mode select "Next Major Holiday|Next Major Holiday,Custom Event"
-- @input evName text "Custom Event Name" "VACATION"
-- @input evDate text "Custom Date (YYYY-MM-DD)" "2026-12-25"
-- @input everyMins number "Auto Scroll Every (min, 0=off)" "60"

local lastAutoMs = 0

local function ymdDays(y, m, d)
  return math.floor(os.time({year = y, month = m, day = d, hour = 12}) / 86400)
end

local function nextHoliday(t)
  local y = t.year
  local today = ymdDays(y, t.month, t.day)
  local list = {
    {name = "CHRISTMAS", m = 12, d = 25},
    {name = "NEW YEAR", m = 1, d = 1},
    {name = "HALLOWEEN", m = 10, d = 31},
    {name = "JULY 4TH", m = 7, d = 4}
  }
  local bestName, bestDays = "NEW YEAR", 9999
  for _, h in ipairs(list) do
    local hd = ymdDays(y, h.m, h.d)
    if hd < today then hd = ymdDays(y + 1, h.m, h.d) end
    local diff = hd - today
    if diff < bestDays then bestDays = diff; bestName = h.name end
  end
  return bestName, bestDays
end

local function computeMsg()
  local t = clock.time()
  if not t.valid then return "WAITING FOR NTP", "Time not synced yet" end
  local today = ymdDays(t.year, t.month, t.day)
  local name, diff
  if app.cfg("mode") == "Custom Event" then
    local y, m, d = string.match(app.cfg("evDate"), "(%d+)%-(%d+)%-(%d+)")
    if y and m and d then
      name = app.cfg("evName")
      diff = ymdDays(tonumber(y), tonumber(m), tonumber(d)) - today
    end
  end
  if not diff then name, diff = nextHoliday(t) end
  if diff == 0 then return name .. " IS TODAY!", name .. ": Today!" end
  if diff < 0 then return name .. " PASSED", name .. ": " .. math.abs(diff) .. "d ago" end
  local unit = (diff == 1) and " DAY LEFT" or " DAYS LEFT"
  return tostring(diff) .. unit .. " TIL " .. name, name .. ": " .. tostring(diff) .. " days left"
end

function onInit()
  app.every(30)
  local _, st = computeMsg()
  app.status(st)
end

function onTick()
  local _, st = computeMsg()
  app.status(st)
  local mins = tonumber(app.cfg("everyMins")) or 0
  if mins > 0 and (millis() - lastAutoMs >= mins * 60000) then
    lastAutoMs = millis()
    local msg = computeMsg()
    clock.scroll(msg, 45)
  end
end

function onTrigger()
  local msg, st = computeMsg()
  app.status(st)
  clock.scroll(msg, 42)
end

function onTap(pin) onTrigger() end
