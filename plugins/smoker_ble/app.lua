-- @name TempSpike Smoker BLE
-- @desc Decodes ThermoPro TP96 BLE packets into PSRAM history charts + target alerts
-- @input targetF number "Target Meat Temp (F)" "165"
-- @input unit select "F|F,C"

local meatF = 0
local ambF = 0
local hasReading = false
local lastAdvMs = 0
local lastPushMs = 0
local lastAlertMs = 0
local alerting = false
local ackedAtTarget = -1
local simActive = false

local function toDisp(tempC)
  local c = tempC
  if app.cfg("unit") == "C" then return c end
  return c * 9 / 5 + 32
end

local function pubNow()
  local tgt = tonumber(app.cfg("targetF")) or 165
  app.pub(string.format('{"has":%s,"meat":%.1f,"amb":%.1f,"target":%.1f,"alert":%s,"unit":%q,"sim":%s}',
    hasReading and "true" or "false", meatF, ambF, tgt, alerting and "true" or "false", app.cfg("unit"), simActive and "true" or "false"))
  if hasReading then
    app.status(string.format("Meat %.0f%s | Amb %.0f%s (Tgt %.0f)", meatF, app.cfg("unit"), ambF, app.cfg("unit"), tgt))
  else
    app.status("Listening for TP96 BLE...")
  end
end

local function applyTemps(mC, aC)
  hasReading = true
  meatF = toDisp(mC)
  ambF = toDisp(aC)
  local now = millis()
  if (now - lastPushMs) >= 3000 then
    lastPushMs = now
    history.push("meat", meatF)
    history.push("ambient", ambF)
  end
  local tgt = tonumber(app.cfg("targetF")) or 165
  if meatF >= tgt and ackedAtTarget ~= tgt then
    alerting = true
  elseif meatF < tgt - 2 then
    alerting = false
    ackedAtTarget = -1
  end
  pubNow()
end

function onInit()
  ble.enable(true)
  app.every(3)
  pubNow()
end

function onBleAdv(dev)
  if not dev or not dev.name or not string.find(dev.name, "TP96", 1, true) then return end
  local h = dev.mfgHex or ""
  if #h ~= 14 and #h ~= 26 then return end
  local probe = tonumber(string.sub(h, 1, 2), 16)
  local mLo = tonumber(string.sub(h, 3, 4), 16)
  local mHi = tonumber(string.sub(h, 5, 6), 16)
  local bLo = tonumber(string.sub(h, 7, 8), 16)
  local bHi = tonumber(string.sub(h, 9, 10), 16)
  local aLo = tonumber(string.sub(h, 11, 12), 16)
  local aHi = tonumber(string.sub(h, 13, 14), 16)
  if not probe or not mLo or not mHi or not aLo or not aHi or not bLo or not bHi then return end
  local meatRaw = mLo + mHi * 256
  local battMv = bLo + bHi * 256
  local ambRaw = aLo + aHi * 256
  if probe > 7 or meatRaw > 530 or ambRaw > 530 or battMv < 1000 or battMv > 6000 then return end
  simActive = false
  lastAdvMs = millis()
  applyTemps(meatRaw - 30, ambRaw - 30)
end

function onTick()
  local now = millis()
  if simActive then
    local step = ((now / 1000) % 45)
    applyTemps(62 + step * 0.4, 107 + math.sin(now / 2000) * 3)
  end
  if alerting and (now - lastAlertMs >= 15000) then
    lastAlertMs = now
    clock.scroll(string.format("SMOKER READY! %.0f%s", meatF, app.cfg("unit")), 38)
  end
end

function onTrigger()
  if alerting then
    alerting = false
    ackedAtTarget = tonumber(app.cfg("targetF")) or 165
    pubNow()
    clock.scroll("SMOKER ACKED", 40)
  elseif hasReading then
    clock.scroll(string.format("MEAT %.0f  AMB %.0f", meatF, ambF), 40)
  else
    clock.scroll("NO TEMPSPIKE SIGNAL", 40)
  end
end

function onMessage(p)
  if p == "sim_on" then simActive = true; lastPushMs = 0; onTick()
  elseif p == "sim_off" then simActive = false; hasReading = false; alerting = false; history.clear("meat"); history.clear("ambient"); pubNow()
  elseif p == "ack" then onTrigger()
  else
    local t = tonumber(string.match(p, "^target=(%d+)$"))
    if t then app.status("Target " .. t .. app.cfg("unit")); ackedAtTarget = -1; pubNow() end
  end
end

function onTap(pin) onTrigger() end
