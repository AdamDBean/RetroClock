-- @name Steam Price Watch
-- @desc Instant loading animation + 1x full scroll; alerts until acked
-- @input appId text "Steam App ID" "681280"
-- @input gameName text "Display Name" "DESCENDERS"
-- @input targetUsd number "Alert Below ($)" "20"
-- @input checkMins number "Check Every (min)" "60"

local fetchedOnce = false
local lastFetchMs = 0
local lastAlertMs = 0
local alerting = false
local loading = false
local inFlight = false
local loadStartMs = 0
local scrollOnReply = false
local lastCents = -1
local lastFmt = "?"
local lastDisc = 0

local function ackCents()
  return tonumber(app.get("acked", "-1")) or -1
end

local function startCheck(withUi)
  local url = "https://store.steampowered.com/api/appdetails?appids=" .. app.cfg("appId") .. "&cc=us&filters=price_overview"
  scrollOnReply = withUi or scrollOnReply
  if withUi then
    loading = true
    loadStartMs = millis()
    clock.takeDisplay(true)
    app.status("Checking Steam...")
  end
  if not inFlight then
    if net.httpGetAsync(url, "onSteamReply") then
      inFlight = true
    else
      loading = false
      if withUi then
        if lastFmt ~= "?" then clock.scroll(app.cfg("gameName") .. " " .. lastFmt, 40) end
        clock.takeDisplay(false)
      end
    end
  end
end

function onSteamReply(code, body)
  inFlight = false
  local showScroll = scrollOnReply
  scrollOnReply = false
  loading = false
  if code ~= 200 or not body then
    app.status("Steam HTTP " .. tostring(code))
    if showScroll then clock.scroll("STEAM ERR " .. tostring(code), 40) end
    clock.takeDisplay(false)
    return
  end
  local id = app.cfg("appId")
  local name = app.cfg("gameName")
  local targetCents = (tonumber(app.cfg("targetUsd")) or 20) * 100
  local pfx = id .. ".data.price_overview."
  local cents = tonumber(json.get(body, pfx .. "final") or json.get(body, "final"))
  local disc = tonumber(json.get(body, pfx .. "discount_percent") or json.get(body, "discount_percent")) or 0
  local fmt = json.get(body, pfx .. "final_formatted") or json.get(body, "final_formatted") or ("$" .. string.format("%.2f", (cents or 0) / 100))
  if not cents then
    app.status("Price unavailable")
    if showScroll then clock.scroll("NO PRICE", 40) end
    clock.takeDisplay(false)
    return
  end
  lastCents = cents
  lastFmt = fmt
  lastDisc = disc

  if cents < targetCents then
    if ackCents() == cents then
      alerting = false
      app.status("SALE " .. fmt .. " (Acked)")
      if showScroll then clock.scroll(name .. " " .. fmt, 40) end
    else
      alerting = true
      lastAlertMs = millis()
      app.status("ALERT! " .. name .. " is " .. fmt .. " (-" .. disc .. "%) - Tap to Ack!")
      clock.scroll(name .. " SALE " .. fmt .. " (-" .. disc .. "%)!", 40)
    end
  else
    alerting = false
    if ackCents() ~= -1 then app.set("acked", "-1") end
    app.status(name .. ": " .. fmt .. " (target < $" .. app.cfg("targetUsd") .. ")")
    if showScroll then
      clock.scroll(name .. " " .. fmt, 40)
    end
  end
  clock.takeDisplay(false)
end

function onRender()
  if not loading then return end
  local leftX = math.floor((32 - clock.textWidth("$...")) / 2)
  local dotX = leftX + clock.textWidth("$") + 1
  clock.drawText("$", leftX, 0)
  local step = math.floor((millis() - loadStartMs) / 140) % 4
  if step > 0 then
    clock.drawText(string.rep(".", step), dotX, 0)
  end
end

function onInit()
  app.every(10)
  app.status("Starting Steam check...")
end

function onTick()
  local now = millis()
  local intervalMs = math.max(5, tonumber(app.cfg("checkMins")) or 60) * 60000
  if (not fetchedOnce) or (now - lastFetchMs >= intervalMs) then
    fetchedOnce = true
    lastFetchMs = now
    startCheck(false)
  end
  if alerting and (now - lastAlertMs >= 20000) then
    lastAlertMs = now
    clock.scroll(app.cfg("gameName") .. " SALE " .. lastFmt .. " (-" .. lastDisc .. "%)!", 40)
  end
end

function onTrigger()
  if alerting then
    alerting = false
    app.set("acked", tostring(lastCents))
    app.status("Acknowledged at " .. lastFmt)
    clock.scroll("ACKED " .. lastFmt, 40)
  else
    lastFetchMs = millis()
    fetchedOnce = true
    startCheck(true)
  end
end

function onTap(pin) onTrigger() end
