-- @name Local Weather (No API Key)
-- @desc Standalone Open-Meteo current temp & forecast using Wi-Fi only
-- @input lat text "Latitude" "42.33"
-- @input lon text "Longitude" "-83.05"
-- @input unit select "F|F,C"
-- @input checkMins number "Refresh Every (min)" "30"

local fetched = false
local lastMs = 0
local scrollNext = false
local loading = false
local lastMsg = ""

local function wmoLabel(c)
  c = tonumber(c) or -1
  if c == 0 then return "CLEAR" end
  if c <= 3 then return "CLOUDY" end
  if c == 45 or c == 48 then return "FOG" end
  if c >= 51 and c <= 67 then return "RAIN" end
  if c >= 71 and c <= 77 then return "SNOW" end
  if c >= 80 and c <= 82 then return "SHOWERS" end
  if c >= 95 then return "STORM" end
  return "WEATHER"
end

local function fetchWeather(withUi)
  local unit = (app.cfg("unit") == "C") and "celsius" or "fahrenheit"
  local url = "https://api.open-meteo.com/v1/forecast?latitude=" .. app.cfg("lat")
    .. "&longitude=" .. app.cfg("lon")
    .. "&current=temperature_2m,weather_code&temperature_unit=" .. unit
  scrollNext = withUi
  if withUi then
    loading = true
    clock.takeDisplay(true)
    app.status("Fetching weather...")
  end
  if not net.httpGetAsync(url, "onWeatherReply") then
    loading = false
    if withUi then
      if lastMsg ~= "" then clock.scroll(lastMsg, 40) end
      clock.takeDisplay(false)
    end
  end
end

function onWeatherReply(code, body)
  local show = scrollNext
  scrollNext = false
  loading = false
  if code ~= 200 or not body then
    app.status("Weather HTTP " .. tostring(code))
    if show then clock.scroll("WX ERR " .. tostring(code), 40) end
    clock.takeDisplay(false)
    return
  end
  local temp = tonumber(json.get(body, "current.temperature_2m"))
  local wcode = tonumber(json.get(body, "current.weather_code"))
  if not temp then
    app.status("Parse error")
    if show then clock.scroll("WX PARSE ERR", 40) end
    clock.takeDisplay(false)
    return
  end
  local deg = (app.cfg("unit") == "C") and "C" or "F"
  local cond = wmoLabel(wcode)
  lastMsg = tostring(math.floor(temp + 0.5)) .. deg .. " " .. cond
  app.status(lastMsg)
  if show then clock.scroll(lastMsg, 42) end
  clock.takeDisplay(false)
end

function onRender()
  if not loading then return end
  local x = math.floor((32 - clock.textWidth("WX...")) / 2)
  clock.drawText("WX", x, 0)
  local dots = math.floor((millis() / 180) % 4)
  if dots > 0 then clock.drawText(string.rep(".", dots), x + clock.textWidth("WX") + 1, 0) end
end

function onInit() app.every(15); app.status("Ready") end

function onTick()
  local iv = math.max(5, tonumber(app.cfg("checkMins")) or 30) * 60000
  if (not fetched) or (millis() - lastMs >= iv) then
    fetched = true; lastMs = millis(); fetchWeather(false)
  end
end

function onTrigger() fetched = true; lastMs = millis(); fetchWeather(true) end
function onTap(pin) onTrigger() end
